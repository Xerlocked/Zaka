// Copyright Zaka Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Movement/ZakaTraversalTypes.h"
#include "ZakaTraverseComponent.generated.h"


class UChooserTable;
class UCharacterMoverComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable)
class ZAKA_API UZakaTraverseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UZakaTraverseComponent();
	
	virtual void BeginPlay() override;
	
	UFUNCTION(BlueprintPure, Category = "TraverseComponent|Function")
	bool GetDoingTraversalAction();
	
	UFUNCTION(Server, Reliable)
	void Server_PerformTraversalAction(const FTraversalCheckResult& InResult);
	
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PerformTraversalAction(const FTraversalCheckResult& InResult);
	
protected:
	UFUNCTION(BlueprintCallable, Category = "TraverseComponent|Function")
	void PerformTraversalAction();
	
	UFUNCTION(BlueprintCallable, Category = "TraverseComponent|Function")
	void TryTraversalAction(FTraversalCheckInputs TraversalInputCheck, bool& TraversalCheckFailed, bool& MontageSelectionFailed);

	/**
	 * In order for the actor to move to the exact points on the obstacle, 
	 * we use a Motion Warping component which warps the montage’s root motion using notify states on the montage. 
	 * This function updates the warp targets in the component using the ledge locations.
	 */
	UFUNCTION(BlueprintCallable, Category = "TraverseComponent|Function")
	void SetWarpTargets();
	
	UFUNCTION(BlueprintCallable, Category = "TraverseComponent|Function")
	void SetMovementMode(EMovementMode NewMovementMode);
	
	UFUNCTION(BlueprintCallable, Category = "TraverseComponent|Function")
	void SetReplicationBehavior(bool bClientAuthoritative);
	
	UFUNCTION(BlueprintImplementableEvent, Category = "TraverseComponent|Function")
	UAnimMontage* EvaluateChooserForTraversal(UAnimInstance* AnimInstance, FTraversalChooserInputs ChooserInputs, FTraversalChooserOutputs& ChooserOutputs);

private:
	UFUNCTION()
	void OnCompletedMontage(FName NotifyName);
	
	UFUNCTION()
	void OnBlendOutMontage(FName NotifyName);
	
	UFUNCTION()
	void OnInterruptedMontage(FName NotifyName);
	
	void FinishTraversal();
	
protected:
	UPROPERTY(EditAnywhere, Category = "Traverse")
	TObjectPtr<UChooserTable> TraversalChooserTable;
	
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
