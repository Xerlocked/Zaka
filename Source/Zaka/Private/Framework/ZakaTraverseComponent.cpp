// Copyright Zaka Project. All Rights Reserved.


#include "Framework/ZakaTraverseComponent.h"

#include "AnimationWarpingLibrary.h"
#include "MotionWarpingComponent.h"
#include "Zaka.h"
#include "ZakaLog.h"
#include "Components/CapsuleComponent.h"
#include "DefaultMovementSet/CharacterMoverComponent.h"
#include "Interfaces/ZakaAnimInterface.h"
#include "Interfaces/ZakaMoverInterface.h"
#include "Interfaces/ZakaPawnInterface.h"
#include "Interfaces/ZakaTraversableInterface.h"
#include "Kismet/KismetSystemLibrary.h"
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

void UZakaTraverseComponent::Server_PerformTraversalAction_Implementation(const FTraversalCheckResult& InResult)
{
	Multicast_PerformTraversalAction(InResult);
}

void UZakaTraverseComponent::Multicast_PerformTraversalAction_Implementation(const FTraversalCheckResult& InResult)
{
	if (GetOwner()->HasAuthority())
	{
		TraversalCheckResult = InResult;
		PerformTraversalAction();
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
	
	CharacterProperties.Capsule->IgnoreComponentWhenMoving(TraversalCheckResult.HitComponent.Get(), true);
	SetMovementMode(MOVE_Flying);
	SetReplicationBehavior(true);
}

void UZakaTraverseComponent::TryTraversalAction(FTraversalCheckInputs TraversalInputCheck, bool& TraversalCheckFailed, bool& MontageSelectionFailed)
{
	// Step 1: Cache some important values for use later in the function.
	if (IZakaPawnInterface* PawnInterface = Cast<IZakaPawnInterface>(GetOwner()))
	{
		CharacterProperties = PawnInterface->GetPropertiesForTraversal();
	}
	
	FVector ActorLocation = GetOwner()->GetActorLocation();
	float CapsuleRadius = CharacterProperties.Capsule->GetScaledCapsuleRadius();
	float CapsuleHalfHeight = CharacterProperties.Capsule->GetScaledCapsuleHalfHeight();
	
	// Step 2.1: Perform a trace in the actor's forward direction to find a Traversable Level Block. If found, set the Hit Component, if not, exit the function.
	FVector TraceStartLocation = ActorLocation + TraversalInputCheck.TraceOriginOffset;
	FVector TraceEndLocation = TraceStartLocation + (TraversalInputCheck.TraceForwardDirection * TraversalInputCheck.TraceForwardDistance) + TraversalInputCheck.TraceEndOffset;
	
	TArray<AActor*> ActorsToIgnore;
	FHitResult HitResult;
	UKismetSystemLibrary::CapsuleTraceSingle(
		GetWorld(),
		TraceStartLocation,
		TraceEndLocation,
		TraversalInputCheck.TraceRadius,
		TraversalInputCheck.TraceHalfHeight,
		TTQ_Traversable,
		false,
		ActorsToIgnore,
		EDrawDebugTrace::None,
		HitResult,
		true
	);
	
	FVector HasRoomCheck_FrontLedgeLocation;
	FVector HasRoomCheck_BackLedgeLocation;
	
	if (HitResult.bBlockingHit)
	{
		if (IZakaTraversableInterface* TraversableActor = Cast<IZakaTraversableInterface>(HitResult.GetActor()))
		{
			// Step 2.2: If a traversable level block was found, get the front and back ledge transforms from it (using its own internal function).
			FTraversalCheckResult LocalTraversalCheckResult;
			LocalTraversalCheckResult.HitComponent = HitResult.Component;
			TraversableActor->GetLedgeTransforms(HitResult.ImpactPoint, ActorLocation, LocalTraversalCheckResult);
			
			// Step 3.1 If the traversable level block has a valid front ledge, continue the function. If not, exit early.
			if (LocalTraversalCheckResult.bHasFrontLedge)
			{
				// Step 3.2: Perform a trace from the actors location up to the front ledge location to determine 
				// if there is room for the actor to move up to it. If so, continue the function. If not, exit early.
				HasRoomCheck_FrontLedgeLocation = LocalTraversalCheckResult.FrontLedgeLocation + 
					LocalTraversalCheckResult.FrontLedgeNormal * (CapsuleRadius + 2.f) + 
						FVector(0.f, 0.f, CapsuleHalfHeight + 2.f);
				
				FHitResult FrontLedgeHitResult;
				UKismetSystemLibrary::CapsuleTraceSingle(
					GetWorld(),
					ActorLocation,
					HasRoomCheck_FrontLedgeLocation,
					CapsuleRadius,
					CapsuleHalfHeight,
					UEngineTypes::ConvertToTraceType(ECC_Visibility),
					false,
					ActorsToIgnore,
					EDrawDebugTrace::None,
					FrontLedgeHitResult,
					true
				);
				
				if (!FrontLedgeHitResult.bBlockingHit && !FrontLedgeHitResult.bStartPenetrating)
				{
					// Step 3.3: save the height of the obstacle using the delta between the actor and front ledge transform.
					FVector AdjustedActorLocation = ActorLocation;
					AdjustedActorLocation.Z -= CapsuleHalfHeight;
					
					AdjustedActorLocation -= LocalTraversalCheckResult.FrontLedgeLocation;
					LocalTraversalCheckResult.ObstacleHeight = FMath::Abs(AdjustedActorLocation.Z);
					
					// Step 3.4: Perform a trace across the top of the obstacle from the front ledge to the back ledge to see if theres room for the actor to move across it.
					HasRoomCheck_BackLedgeLocation = LocalTraversalCheckResult.BackLedgeLocation + 
					LocalTraversalCheckResult.BackLedgeNormal * (CapsuleRadius + 2.f) + 
						FVector(0.f, 0.f, CapsuleHalfHeight + 2.f);
					
					FHitResult BackLedgeHitResult;
					bool BackLedgeTraceResult = UKismetSystemLibrary::CapsuleTraceSingle(
						GetWorld(),
						HasRoomCheck_FrontLedgeLocation,
						HasRoomCheck_BackLedgeLocation,
						CapsuleRadius,
						CapsuleHalfHeight,
						UEngineTypes::ConvertToTraceType(ECC_Visibility),
						false,
						ActorsToIgnore,
						EDrawDebugTrace::None,
						BackLedgeHitResult,
						true
					);
					
					if (!BackLedgeTraceResult)
					{
						// Step 3.5: If there is room, save the obstacle depth using the difference between the front and back ledge locations.
						LocalTraversalCheckResult.ObstacleDepth = (LocalTraversalCheckResult.FrontLedgeLocation - LocalTraversalCheckResult.BackLedgeLocation).Size2D();
						
						// Step 3.6: Trace downward from the back ledge location (using the height of the obstacle for the distance) to find the floor. 
						// If there is a floor, save its location and the back ledges height (using the distance between the back ledge and the floor). 
						// If no floor was found, invalidate the back floor.
						FVector BackFloorEndLocation = LocalTraversalCheckResult.BackLedgeLocation + 
							LocalTraversalCheckResult.BackLedgeNormal * (CapsuleRadius + 2.f) -
								FVector(0.f, 0.f, 50.f);
						
						FHitResult BackLedgeLocationHitResult;
						UKismetSystemLibrary::CapsuleTraceSingle(
							GetWorld(),
							HasRoomCheck_BackLedgeLocation,
							BackFloorEndLocation,
							CapsuleRadius,
							CapsuleHalfHeight,
							UEngineTypes::ConvertToTraceType(ECC_Visibility),
							false,
							ActorsToIgnore,
							EDrawDebugTrace::None,
							BackLedgeLocationHitResult,
							true
						);
						
						if (BackLedgeLocationHitResult.bBlockingHit)
						{
							LocalTraversalCheckResult.bHasBackFloor = true;
							LocalTraversalCheckResult.BackFloorLocation = BackLedgeLocationHitResult.ImpactPoint;
							LocalTraversalCheckResult.BackLedgeHeight = FMath::Abs((BackLedgeLocationHitResult.ImpactPoint - LocalTraversalCheckResult.BackLedgeLocation).Z);
						}
						else
						{
							LocalTraversalCheckResult.bHasBackFloor = false;
						}
					}
					else
					{
						// Step 3.5: If there is not room, save the obstacle depth using the difference between the front ledge and the trace impact point, and invalidate the back ledge.	
						LocalTraversalCheckResult.ObstacleDepth = 
							(BackLedgeHitResult.ImpactPoint - LocalTraversalCheckResult.FrontLedgeLocation).Size2D();
						LocalTraversalCheckResult.bHasBackLedge = false;
					}
				}
				else
				{
					LocalTraversalCheckResult.bHasFrontLedge = false;
					TraversalCheckFailed = true;
					MontageSelectionFailed = false;
					return;
				}
			}
			else
			{
				TraversalCheckFailed = true;
				MontageSelectionFailed = false;
				return;
			}
			
			// Step 4.1: Send the front ledge location to the Anim BP using an interface. 
			// This transform will be used for a custom channel within the following Motion Matching search.
			IZakaAnimInterface* ZakaAnim =  CastChecked<IZakaAnimInterface>(CharacterProperties.Mesh->GetAnimInstance());
			
			FTransform InteractionTransform(FRotationMatrix::MakeFromZ(LocalTraversalCheckResult.FrontLedgeNormal).Rotator());
			InteractionTransform.SetLocation(LocalTraversalCheckResult.FrontLedgeLocation);
			InteractionTransform.SetScale3D(FVector(1.f, 1.f, 1.f));
			ZakaAnim->SetInteractionTransform(InteractionTransform);
			
			// Step 4.2: Evaluate a chooser with a PoseMatch Column to select the best montages that match the conditions of the traversal check (Inside the Chooser, the Posematch Column is at the far right).
			// The chooser outputs the best montage with the right entry frame (start time) based on the distance to the ledge, and the current characters pose(through anim instance). The Treversal Check struct is updated with this data and will be used to play the montage through the PerformTraversalAction fucntion in Step: 5.5.
			FTraversalChooserInputs ChooserInputs;
			ChooserInputs.ActionType = LocalTraversalCheckResult.ActionType;
			ChooserInputs.bHasFrontLedge = LocalTraversalCheckResult.bHasFrontLedge;
			ChooserInputs.bHasBackLedge = LocalTraversalCheckResult.bHasBackLedge;
			ChooserInputs.bHasBackFloor = LocalTraversalCheckResult.bHasBackFloor;
			ChooserInputs.ObstacleHeight = LocalTraversalCheckResult.ObstacleHeight;
			ChooserInputs.ObstacleDepth = LocalTraversalCheckResult.ObstacleDepth;
			ChooserInputs.BackLedgeHeight = LocalTraversalCheckResult.BackLedgeHeight;
			ChooserInputs.DistanceToLedge = FVector::Distance(LocalTraversalCheckResult.FrontLedgeLocation, CharacterProperties.Mesh->GetComponentLocation());
			ChooserInputs.MovementMode = CharacterProperties.MovementMode;
			ChooserInputs.Gait = CharacterProperties.Gait;
			ChooserInputs.Speed = CharacterProperties.Speed;
			ChooserInputs.PoseHistoryRef = ZakaAnim->GetPoseHistory();
			
			FTraversalChooserOutputs ChooserOutputs;
			
			UAnimMontage* ChooserMontage = EvaluateChooserForTraversal(CharacterProperties.Mesh->GetAnimInstance(), ChooserInputs, ChooserOutputs);
			
			LocalTraversalCheckResult.ActionType = ChooserOutputs.ActionType;
			LocalTraversalCheckResult.ChosenMontage = ChooserMontage;
			LocalTraversalCheckResult.StartTime = ChooserOutputs.MontageStartTime;
			LocalTraversalCheckResult.PlayRate = 1.f;
			
			// Step 5.1: Continue if there is a valid action type. If none of the conditions were met, no action can be performed, therefore exit the function.
			if (LocalTraversalCheckResult.ActionType != ETraversalActionType::None)
			{
				TraversalCheckResult = LocalTraversalCheckResult;
				PerformTraversalAction();
				Server_PerformTraversalAction(TraversalCheckResult);
				TraversalCheckFailed = false;
				MontageSelectionFailed = false;
			}
			else
			{
				TraversalCheckFailed = true;
				MontageSelectionFailed = false;
			}
		}
		else
		{
			TraversalCheckFailed = true;
			MontageSelectionFailed = false;
		}
	}
	else
	{
		TraversalCheckFailed = true;
		MontageSelectionFailed = false;
	}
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
	
	CharacterProperties.Capsule->IgnoreComponentWhenMoving(TraversalCheckResult.HitComponent.Get(), false);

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


