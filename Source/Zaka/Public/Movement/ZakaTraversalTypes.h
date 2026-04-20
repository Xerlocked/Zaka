// Copyright Zaka Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ZakaMovementTypes.h"
#include "PoseSearch/PoseSearchHistory.h"
#include "ZakaTraversalTypes.generated.h"

class UMotionWarpingComponent;
class UCapsuleComponent;
class UAnimMontage;
class UPrimitiveComponent;

/**
 * Traversal action types
 */
UENUM(BlueprintType)
enum class ETraversalActionType : uint8
{
	None,
	Hurdle,
	Vault,
	Mantle
};

/**
 * Result structure for traversal checks
 */
USTRUCT(BlueprintType)
struct FTraversalCheckResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	ETraversalActionType ActionType = ETraversalActionType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	bool bHasFrontLedge = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	FVector FrontLedgeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	FVector FrontLedgeNormal = FVector::UpVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	bool bHasBackLedge = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	FVector BackLedgeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	FVector BackLedgeNormal = FVector::UpVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	bool bHasBackFloor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	FVector BackFloorLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float ObstacleHeight = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float ObstacleDepth = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float BackLedgeHeight = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	TWeakObjectPtr<UPrimitiveComponent> HitComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	TObjectPtr<UAnimMontage> ChosenMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float StartTime = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float PlayRate = 1.0f;
};

USTRUCT(BlueprintType)
struct FTraversalCheckInputs
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	FVector TraceForwardDirection = FVector::ZeroVector;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float TraceForwardDistance = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	FVector TraceOriginOffset = FVector::ZeroVector;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	FVector TraceEndOffset = FVector::ZeroVector;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float TraceRadius = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float TraceHalfHeight = 0.0f;
};

USTRUCT(BlueprintType)
struct FTraversalChooserInputs
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	ETraversalActionType ActionType = ETraversalActionType::None;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	bool bHasFrontLedge = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	bool bHasBackLedge = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	bool bHasBackFloor = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float ObstacleHeight = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float ObstacleDepth = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float BackLedgeHeight = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float DistanceToLedge = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	EMoverMovementMode MovementMode = EMoverMovementMode::OnGround;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	EGait Gait = EGait::None;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float Speed = 0.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	FPoseHistoryReference PoseHistoryRef;
};

USTRUCT(BlueprintType)
struct FTraversalChooserOutputs
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	ETraversalActionType ActionType = ETraversalActionType::None;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float MontageStartTime = 0.0f;
};

/**
 * Result structure for CharacterProperties
 */
USTRUCT(BlueprintType)
struct FCharacterPropertiesForTraversal
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	TObjectPtr<UCapsuleComponent> Capsule = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	TObjectPtr<USkeletalMeshComponent> Mesh = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	TObjectPtr<UMotionWarpingComponent> MotionWarping = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	EMoverMovementMode MovementMode = EMoverMovementMode::OnGround;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	EGait Gait = EGait::None;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal")
	float Speed = 0.0f;
};