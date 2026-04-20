// Copyright Zaka Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MoverDataModelTypes.h"
#include "MoverSimulationTypes.h"
#include "Characters/ZakaBasePawn.h"
#include "Interfaces/ZakaMoverInterface.h"
#include "Interfaces/ZakaPawnInterface.h"
#include "Movement/ZakaInputTypes.h"
#include "ZakaPlayerCharacter.generated.h"

class UZakaTraverseComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
class UMotionWarpingComponent;
struct FInputActionValue;

/**
 * AZakaPlayerCharacter
 * 
 * 플레이어 전용 Pawn. 3인칭 카메라 + Enhanced Input 바인딩을 포함.
 * CachedMoveInput / bIsJumpPressed는 향후 MoverComponent의
 * ProduceInput에서 소비하기 위한 입력 캐시.
 */
UCLASS()
class ZAKA_API AZakaPlayerCharacter : public AZakaBasePawn, public IZakaPawnInterface, public IZakaMoverInterface, public IMoverInputProducerInterface
{
	GENERATED_BODY()

public:
	AZakaPlayerCharacter();


	virtual void BeginPlay() override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	virtual void Tick(float DeltaSeconds) override;
	
	UFUNCTION()
	void OnMovementModeChanged(const FName& PreviousMovementModeName, const FName& NewMovementModeName);
	
	UFUNCTION()
	void OnPreSimulateTick(const FMoverTimeStep& TimeStep, const FMoverInputCmdContext& InputCmd);
	
	UFUNCTION(BlueprintCallable, Category = "Input")
	void SetupInput();
	
	UFUNCTION(BlueprintPure, Category = "Mover")
	EMoverMovementMode GetCurrentMovementMode() const;

	UFUNCTION(BlueprintPure, Category = "Traversal")
	FTraversalCheckInputs GetTraversalCheckInputs() const;

	// ~~ Begin IZakaPawnInterface Implementation ~~
	virtual void GetPropertiesForTraversal(FCharacterPropertiesForTraversal& OutProperty) const override;
	// ~~ End IZakaPawnInterface Implementation ~~
	
	// ~~ Begin IZakaMoverInterface Implementation ~~
	virtual UCharacterMoverComponent* GetMover() const override;
	// ~~ End IZakaMoverInterface Implementation ~~
	
	virtual void ProduceInput_Implementation(int32 SimTimeMs, FMoverInputCmdContext& InputCmdResult) override;
	
private:
	void CacheInputsFromMover();
	
	void GetMovementDirectionAndOffset(EMovementDirection& OutDirection, float& OutOffset) const;
	
protected:
	// --- Camera ---
	// Todo: switch to Gameplay Camera

	/** 카메라 붐 (Pawn 회전과 독립) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArmComponent;

	/** 3인칭 카메라 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> CameraComponent;

	// --- Input Mapping Context (에디터에서 할당) ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCharacterMoverComponent> Mover;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UMotionWarpingComponent> MotionWarpingComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	FPlayerInputState PlayerInputState;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mover")
	TMap<FName, EMoverMovementMode> MovementModeMap;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Mover")
	FCharacterDefaultInputs MoverDefaultInputsPreSim;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Mover")
	FCharacterDefaultInputs MoverDefaultInputsPostSim;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Mover")
	FMoverCustomInputs MoverCustomInputsPreSim;
	
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Mover")
	FMoverCustomInputs MoverCustomInputsPostSim;
	
	/** 점프 입력 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bIsJumpPressed = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	float ControlRotationRate;
	
private:
	// --- Camera Defaults ---
	static constexpr float DefaultArmLength = 400.0f;
	static constexpr float DefaultSocketOffsetZ = 80.0f;
};
