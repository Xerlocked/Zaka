// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ZakaTraversableInterface.generated.h"

struct FTraversalCheckResult;
// This class does not need to be modified.
UINTERFACE()
class UZakaTraversableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class ZAKA_API IZakaTraversableInterface
{
	GENERATED_BODY()

public:
	virtual void GetLedgeTransforms(FVector HitLocation, FVector ActorLocation, FTraversalCheckResult& OutTraversalCheckResult) = 0;
};
