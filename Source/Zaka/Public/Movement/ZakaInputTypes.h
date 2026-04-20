// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ZakaMovementTypes.h"
#include "ZakaInputTypes.generated.h"


USTRUCT(BlueprintType)
struct FPlayerInputState
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bWantsToSprint = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bWantsToCrouch = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bWantsToWalk = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bWantsToStrafe = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bWantsToAim = false;
};

USTRUCT(BlueprintType)
struct FMoverCustomInputs : public FMoverDataStructBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	ERotationMode RotationMode;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	EGait Gait;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	EMovementDirection MovementDirection;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	float RotationOffset;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	float ControlRotationRate;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool WantsToCrouch;
};
