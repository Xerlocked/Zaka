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
struct FInputActionValue;

/**
 * AZakaPlayerCharacter
 * 
 * 플레이어 전용 Pawn. 3인칭 카메라 + Enhanced Input 바인딩을 포함.
 * CachedMoveInput / bIsJumpPressed는 향후 MoverComponent의
 * ProduceInput에서 소비하기 위한 입력 캐시.
 */
UCLASS()
class ZAKA_API AZakaPlayerCharacter : public AZakaBasePawn, public IZakaPawnInterface, public IZakaMoverInterface
{
	GENERATED_BODY()

public:
	AZakaPlayerCharacter();


	virtual void BeginPlay() override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UFUNCTION()
	void OnMovementModeChanged(const FName& PreviousMovementModeName, const FName& NewMovementModeName);
	
	UFUNCTION()
	void OnPreSimulateTick(const FMoverTimeStep& TimeStep, const FMoverInputCmdContext& InputCmd);
	
	UFUNCTION(BlueprintCallable, Category = "Input")
	void SetupInput();
	
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Mover")
	EMoverMovementMode GetCurrentMovementMode() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Traversal")
	FTraversalCheckInputs GetTraversalCheckInputs() const;

	// ~~ Begin IZakaPawnInterface Implementation ~~
	virtual FCharacterPropertiesForTraversal GetPropertiesForTraversal() const override;
	// ~~ End IZakaPawnInterface Implementation ~~
	
	// ~~ Begin IZakaMoverInterface Implementation ~~
	virtual UCharacterMoverComponent* GetMover() const override;
	// ~~ End IZakaMoverInterface Implementation ~~
	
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

	// --- Cached Input State ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	FVector2D CachedMoveInput;

	/** 점프 입력 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bIsJumpPressed;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCharacterMoverComponent> Mover;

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
	
private:
	// --- Camera Defaults ---
	static constexpr float DefaultArmLength = 400.0f;
	static constexpr float DefaultSocketOffsetZ = 80.0f;
};
