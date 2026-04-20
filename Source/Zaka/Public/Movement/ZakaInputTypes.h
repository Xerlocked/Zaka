// Copyright Zaka Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ZakaMovementTypes.h"
#include "MoverTypes.h"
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
	
	FMoverCustomInputs()
		: RotationMode(ERotationMode::OrientToMovement)
		, Gait(EGait::None)
		, MovementDirection(EMovementDirection::F)
		, RotationOffset(0.0f)
		, ControlRotationRate(0.0f)
		, WantsToCrouch(false)
	{
	}
	
	virtual ~FMoverCustomInputs() {}
	
	bool operator==(const FMoverCustomInputs& Other) const
	{
		return RotationMode == Other.RotationMode
			&& Gait == Other.Gait
			&& MovementDirection == Other.MovementDirection
			&& RotationOffset == Other.RotationOffset
			&& ControlRotationRate == Other.ControlRotationRate
			&& WantsToCrouch == Other.WantsToCrouch;
	}
	
	bool operator!=(const FMoverCustomInputs& Other) const { return !operator==(Other); }
	
	virtual FMoverDataStructBase* Clone() const override;
	virtual bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess) override;
	virtual UScriptStruct* GetScriptStruct() const override { return StaticStruct(); }
	virtual void ToString(FAnsiStringBuilderBase& Out) const override;
	virtual void AddReferencedObjects(FReferenceCollector& Collector) override { Super::AddReferencedObjects(Collector); }
	virtual bool ShouldReconcile(const FMoverDataStructBase& AuthorityState) const override;
	virtual void Interpolate(const FMoverDataStructBase& From, const FMoverDataStructBase& To, float Pct) override;
	virtual void Merge(const FMoverDataStructBase& From) override;
	virtual void Decay(float DecayAmount) override;
};