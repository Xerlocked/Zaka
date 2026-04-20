// Copyright Zaka Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ZakaMovementTypes.generated.h"

/**
 * Gait types
 */
UENUM(BlueprintType)
enum class EGait : uint8
{
	None,
	Walk,
	Run,
	Sprint
};

UENUM(BlueprintType)
enum class EMoverMovementMode : uint8
{
	OnGround,
	InAir,
	Sliding,
	Traversing
};

UENUM(BlueprintType)
enum class EMovementDirection : uint8
{
	F,
	B,
	LL,
	LR,
	RL,
	RR
};

UENUM(BlueprintType)
enum class ERotationMode : uint8
{
	OrientToMovement,
	Strafe,
	Aim
};