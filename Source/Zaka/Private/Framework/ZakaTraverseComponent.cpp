// Copyright Zaka Project. All Rights Reserved.


#include "Framework/ZakaTraverseComponent.h"

#include "AnimationWarpingLibrary.h"
#include "MotionWarpingComponent.h"
#include "ZakaLog.h"
#include "Components/CapsuleComponent.h"
#include "DefaultMovementSet/CharacterMoverComponent.h"
#include "Interfaces/ZakaMoverInterface.h"
#include "Interfaces/ZakaPawnInterface.h"
#include "MoveLibrary/PlayMoverMontageCallbackProxy.h"


UZakaTraverseComponent::UZakaTraverseComponent()
{
	
}

void UZakaTraverseComponent::BeginPlay()
{
	Super::BeginPlay();
	
	if (IZakaPawnInterface* PawnInterface = Cast<IZakaPawnInterface>(GetOwner()))
	{
		CharacterProperties = PawnInterface->GetPropertiesForTraversal();
	}
	else
	{
		ZAKA_WARNING("Owner does not implement IZakaPawnInterface. TraverseComponent will not function properly.");
	}
	
	if (IZakaMoverInterface* MoverInterface = Cast<IZakaMoverInterface>(GetOwner()))
	{
		Mover = MoverInterface->GetMoverComponent();
	}
	else
	{
		ZAKA_WARNING("Owner does not implement IZakaMoverInterface. TraverseComponent will not function properly.");
	}
}

void UZakaTraverseComponent::PerformTraversalAction()
{
	// Proxy Play Anim Montage
	 UPlayMoverMontageCallbackProxy* MoverMontage = UPlayMoverMontageCallbackProxy::CreateProxyObjectForPlayMoverMontage
	(
	 	Mover,
		TraversalCheckResult.ChosenMontage, 
		TraversalCheckResult.PlayRate, 
		TraversalCheckResult.StartTime
	);
	
	MoverMontage->OnCompleted.AddUniqueDynamic(this, &UZakaTraverseComponent::OnCompletedMontage);
	MoverMontage->OnBlendOut.AddUniqueDynamic(this, &UZakaTraverseComponent::OnBlendOutMontage);
	MoverMontage->OnInterrupted.AddUniqueDynamic(this, &UZakaTraverseComponent::OnInterruptedMontage);
	
	bDoingTraversalAction = true;
	SetWarpTargets();
	
	CharacterProperties.Capsule->IgnoreComponentWhenMoving(TraversalCheckResult.HitComponent, true);
	SetMovementMode(MOVE_Flying);
	SetReplicationBehavior(true);
}

void UZakaTraverseComponent::TryTraversalAction(float TraversalInputCheck, bool& TraversalCheckFailed, bool& MontageSelectionFailed)
{
	
}

void UZakaTraverseComponent::SetWarpTargets()
{
	// Update the FrontLedge warp target using the front ledge's location and rotation.
	UMotionWarpingComponent* MotionWarp = CharacterProperties.MotionWarping;
	check(MotionWarp);
	
	const FVector TargetLocation = TraversalCheckResult.FrontLedgeLocation + FVector(0.0f, 0.0f, 0.5f);
	const FRotator TargetRotation = (-TraversalCheckResult.FrontLedgeNormal).Rotation();
	
	MotionWarp->AddOrUpdateWarpTargetFromLocationAndRotation(
		FName("FrontLedge"),
		TargetLocation,
		TargetRotation
	);
	
	float AnimationDistanceFromLedgeToBackLedge = 0.0f;
	float AnimationDistanceFromLedgeToBackFloor = 0.0f;
	
	// If the action type was a hurdle or a vault, we need to also update the BackLedge target. If it is not a hurdle or vault, remove it.
	if (TraversalCheckResult.ActionType == ETraversalActionType::Hurdle || TraversalCheckResult.ActionType == ETraversalActionType::Vault)
	{
		// Because the traversal animations move at different distances (no fixed metrics), 
		// we need to know how far the animation moves in order to warp it properly. 
		// Here we cache a curve value at the end of the Back Ledge warp window to determine 
		// how far the animation is from the front ledge once the character reaches the back ledge location in the animation.
		TArray<FMotionWarpingWindowData> BackLedgeWarpWindows;
		UMotionWarpingUtilities::GetMotionWarpingWindowsForWarpTargetFromAnimation(
			TraversalCheckResult.ChosenMontage,
			FName("BackLedge"),
			BackLedgeWarpWindows
		);
		
		if (BackLedgeWarpWindows.Num() > 0)
		{
			UAnimationWarpingLibrary::GetCurveValueFromAnimation(
				TraversalCheckResult.ChosenMontage,
				FName("Distance_From_Ledge"),
				BackLedgeWarpWindows[0].EndTime,
				AnimationDistanceFromLedgeToBackLedge
			);
			
			// Update the BackLedge warp target.
			MotionWarp->AddOrUpdateWarpTargetFromLocationAndRotation(
				FName("BackLedge"),
				TraversalCheckResult.BackLedgeLocation,
				FRotator::ZeroRotator
			);
		}
		else
		{
			MotionWarp->RemoveWarpTarget(FName("BackLedge"));
		}
	}
	else
	{
		MotionWarp->RemoveWarpTarget(FName("BackLedge"));
	}
	
	// If the action type was a hurdle, we need to also update the BackFloor target. If it is not a hurdle, remove it.
	if (TraversalCheckResult.ActionType == ETraversalActionType::Hurdle)
	{
		// Caches a curve value at the end of the Back Floor warp window to determine
		// how far the animation is from the front ledge once the character touches the ground.
		TArray<FMotionWarpingWindowData> BackFloorWarpWindows;
		UMotionWarpingUtilities::GetMotionWarpingWindowsForWarpTargetFromAnimation(
			TraversalCheckResult.ChosenMontage,
			FName("BackFloor"),
			BackFloorWarpWindows
		);
		
		if (BackFloorWarpWindows.Num() > 0)
		{
			UAnimationWarpingLibrary::GetCurveValueFromAnimation(
				TraversalCheckResult.ChosenMontage,
				FName("Distance_From_Ledge"),
				BackFloorWarpWindows[0].EndTime,
				AnimationDistanceFromLedgeToBackLedge
			);
			
			// Since the animations may land on the floor at different distances (a run hurdle may travel further than a walk or stand hurdle), 
			// use the total animated distance away from the back ledge as the X and Y values of the BackFloor warp point. 
			// This could technically cause some collision issues if the floor is not flat, or there is an obstacle in the way,
			// therefore, having fixed metrics for all traversal animations would be an improvement.
			
			const float LedgeToFloorOffset = FMath::Abs(AnimationDistanceFromLedgeToBackLedge - AnimationDistanceFromLedgeToBackFloor);
			
			FVector NewBackFloorLocation = TraversalCheckResult.BackLedgeLocation + FVector(TraversalCheckResult.BackLedgeNormal * LedgeToFloorOffset);
			NewBackFloorLocation.Z =  TraversalCheckResult.BackFloorLocation.Z;
			
			// Update the BackFloor warp target.
			MotionWarp->AddOrUpdateWarpTargetFromLocationAndRotation(
				FName("BackFloor"),
				NewBackFloorLocation,
				FRotator::ZeroRotator
			);
		}
		else
		{
			MotionWarp->RemoveWarpTarget(FName("BackFloor"));
		}
	}
	else
	{
		MotionWarp->RemoveWarpTarget(FName("BackFloor"));
	}
}

void UZakaTraverseComponent::SetMovementMode(const EMovementMode NewMovementMode)
{
	FName MovementModeName = FName("Walking");
	switch (NewMovementMode)
	{
		case MOVE_None:
		case MOVE_Walking:
		case MOVE_NavWalking:
		case MOVE_Swimming:
		case MOVE_Custom:
		case MOVE_MAX:
		break;
		
		case MOVE_Flying:
			MovementModeName = FName("Flying");
			break;
		
		case MOVE_Falling:
			MovementModeName = FName("Falling");
			break;
	}
	
	Mover->QueueNextMode(MovementModeName);
}

void UZakaTraverseComponent::SetReplicationBehavior(bool bClientAuthoritative)
{
	// Maybe CMC only.
}

void UZakaTraverseComponent::OnCompletedMontage(FName NotifyName)
{
	ZAKA_LOG("Mover Play Montage Completed");
	FinishTraversal();
}

void UZakaTraverseComponent::OnBlendOutMontage(FName NotifyName)
{
	ZAKA_LOG("Mover Play Montage BlendOut");
	FinishTraversal();
}

void UZakaTraverseComponent::OnInterruptedMontage(FName NotifyName)
{
	ZAKA_LOG("Mover Play Montage Interrupt");
	FinishTraversal();
}

void UZakaTraverseComponent::FinishTraversal()
{
	bDoingTraversalAction = false;
	
	CharacterProperties.Capsule->IgnoreComponentWhenMoving(TraversalCheckResult.HitComponent, false);

	switch (TraversalCheckResult.ActionType)
	{
		case ETraversalActionType::None:
			SetMovementMode(MOVE_Walking);
		break;
		
		case ETraversalActionType::Mantle:
			SetMovementMode(MOVE_Walking);
		break;
		
		case ETraversalActionType::Hurdle:
			SetMovementMode(MOVE_Walking);
		break;
		
		case ETraversalActionType::Vault:
			SetMovementMode(MOVE_Falling);
		break;
	}
	
	GetWorld()->GetTimerManager().SetTimer(TraversalTimerHandle, FTimerDelegate::CreateLambda([this]()
	{
		SetReplicationBehavior(false);
	}), 0.2f, false);
}


