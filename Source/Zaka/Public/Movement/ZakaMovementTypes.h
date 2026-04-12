// Fill out your copyright notice in the Description page of Project Settings.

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