// Copyright Zaka Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Movement/ZakaTraversalTypes.h"
#include "UObject/Interface.h"
#include "ZakaPawnInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType)
class UZakaPawnInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * IZakaPawnInterface
 * 
 * 캐릭터 및 폰(Pawn) 관련 공통 데이터 및 기능을 제공하기 위한 인터페이스.
 * 언리얼 인터페이스 기본형으로, 구현체에서 구체적인 기능을 오버라이드합니다.
 */
class ZAKA_API IZakaPawnInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	virtual void GetPropertiesForTraversal(FCharacterPropertiesForTraversal& OutProperty) const = 0;
	
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	FVector GetMoveInput();
	
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	FRotator GetAimingRotation();
	
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	ERotationMode GetRotationMode();
	
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	FVector GetOrientationIntent();
	
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	EGait GetGait();
};
