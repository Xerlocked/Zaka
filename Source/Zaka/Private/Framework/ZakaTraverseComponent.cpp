// Copyright Zaka Project. All Rights Reserved.


#include "Framework/ZakaTraverseComponent.h"

#include "ZakaLog.h"
#include "Components/CapsuleComponent.h"
#include "DefaultMovementSet/CharacterMoverComponent.h"
#include "MoveLibrary/PlayMoverMontageCallbackProxy.h"


UZakaTraverseComponent::UZakaTraverseComponent()
{
	
}

void UZakaTraverseComponent::BeginPlay()
{
	Super::BeginPlay();
	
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
	SetMovementMode(EMoverMovementMode::InAir);
	SetReplicationBehavior(true);
}

void UZakaTraverseComponent::TryTraversalAction(float TraversalInputCheck, bool& TraversalCheckFailed, bool& MontageSelectionFailed)
{
	
}

void UZakaTraverseComponent::SetWarpTargets()
{
}

void UZakaTraverseComponent::SetMovementMode(EMoverMovementMode NewMovementMode)
{
}

void UZakaTraverseComponent::SetReplicationBehavior(bool bClientAuthoritative)
{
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
			SetMovementMode(EMoverMovementMode::OnGround);
			break;
		case ETraversalActionType::Vault:
			SetMovementMode(EMoverMovementMode::InAir);
			break;
		case ETraversalActionType::Mantle:
			SetMovementMode(EMoverMovementMode::OnGround);
			break;
		case ETraversalActionType::Hurdle:
			SetMovementMode(EMoverMovementMode::OnGround);
			break;
	}
	
	GetWorld()->GetTimerManager().SetTimer(TraversalTimerHandle, FTimerDelegate::CreateLambda([this]()
	{
		SetReplicationBehavior(false);
	}), 0.2f, false);
}


