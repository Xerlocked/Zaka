// Copyright Zaka Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ZakaMoverInterface.generated.h"

class UCharacterMoverComponent;

// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType)
class UZakaMoverInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * IZakaMoverInterface
 * 
 * MoverComponent를 반환하기 위한 인터페이스.
 */
class ZAKA_API IZakaMoverInterface
{
	GENERATED_BODY()

public:
	/** 해당 객체의 MoverComponent를 반환합니다. */
	UFUNCTION(BlueprintCallable, Category = "Mover")
	virtual UCharacterMoverComponent* GetMoverComponent() const = 0;
};
