// Copyright Zaka Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Movement/ZakaTraversalTypes.h"
#include "ZakaTraverseComponent.generated.h"


class UCharacterMoverComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ZAKA_API UZakaTraverseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UZakaTraverseComponent();
	
	virtual void BeginPlay() override;
	
protected:
	UFUNCTION(BlueprintCallable, Category = "TraverseComponent|Function")
	void PerformTraversalAction();
	
	UFUNCTION(BlueprintCallable, Category = "TraverseComponent|Function")
	void TryTraversalAction(float TraversalInputCheck, bool& TraversalCheckFailed, bool& MontageSelectionFailed);

	/**
	 * In order for the actor to move to the exact points on the obstacle, 
	 * we use a Motion Warping component which warps the montage’s root motion using notify states on the montage. 
	 * This function updates the warp targets in the component using the ledge locations.
	 */
	UFUNCTION(BlueprintCallable, Category = "TraverseComponent|Function")
	void SetWarpTargets();
	
	UFUNCTION(BlueprintCallable, Category = "TraverseComponent|Function")
	void SetMovementMode(EMoverMovementMode NewMovementMode);
	
	UFUNCTION(BlueprintCallable, Category = "TraverseComponent|Function")
	void SetReplicationBehavior(bool bClientAuthoritative);

private:
	UFUNCTION()
	void OnCompletedMontage(FName NotifyName);
	
	UFUNCTION()
	void OnBlendOutMontage(FName NotifyName);
	
	UFUNCTION()
	void OnInterruptedMontage(FName NotifyName);
	
	void FinishTraversal();
	
private:
	UPROPERTY(VisibleAnywhere, Category = "Componenet")
	TObjectPtr<UCharacterMoverComponent> Mover;
	
	UPROPERTY(VisibleAnywhere, Category = "Traverse")
	FCharacterPropertiesForTraversal CharacterProperties;
	
	UPROPERTY(VisibleAnywhere, Category = "Traverse")
	FTraversalCheckResult TraversalCheckResult;
	
	UPROPERTY(EditDefaultsOnly, Category = "Traverse")
	bool bDoingTraversalAction;
	
	FTimerHandle TraversalTimerHandle;
};
