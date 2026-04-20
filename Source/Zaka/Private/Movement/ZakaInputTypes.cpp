// Copyright Zaka Project. All Rights Reserved.

#include "Movement/ZakaInputTypes.h"

FMoverDataStructBase* FMoverCustomInputs::Clone() const
{
	FMoverCustomInputs* CopyPtr = new FMoverCustomInputs(*this);
	return CopyPtr;
}

bool FMoverCustomInputs::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	FMoverDataStructBase::NetSerialize(Ar, Map, bOutSuccess);
	
	Ar << RotationMode;
	Ar << Gait;
	Ar << MovementDirection;
	Ar << RotationOffset;
	Ar << ControlRotationRate;
	Ar.SerializeBits(&WantsToCrouch, 1);

	bOutSuccess = true;
	return true;
}

void FMoverCustomInputs::ToString(FAnsiStringBuilderBase& Out) const
{
	FMoverDataStructBase::ToString(Out);
	
	Out.Appendf("RotationMode: %i\n", static_cast<int32>(RotationMode));
	Out.Appendf("Gait: %i\n", static_cast<int32>(Gait));
	Out.Appendf("MovementDirection: %i\n", static_cast<int32>(MovementDirection));
	Out.Appendf("RotationOffset: %.2f\n", RotationOffset);
	Out.Appendf("ControlRotationRate: %.2f\n", ControlRotationRate);
	Out.Appendf("WantsToCrouch: %i\n", WantsToCrouch ? 1 : 0);
}

bool FMoverCustomInputs::ShouldReconcile(const FMoverDataStructBase& AuthorityState) const
{
	const FMoverCustomInputs& TypedAuthority = static_cast<const FMoverCustomInputs&>(AuthorityState);
	return *this != TypedAuthority;
}

void FMoverCustomInputs::Interpolate(const FMoverDataStructBase& From, const FMoverDataStructBase& To, float Pct)
{
	const FMoverCustomInputs& TypedFrom = static_cast<const FMoverCustomInputs&>(From);
	const FMoverCustomInputs& TypedTo = static_cast<const FMoverCustomInputs&>(To);

	// 열거형/불리언 같은 이산 값은 가까운 쪽 상태로 스냅
	const FMoverCustomInputs* ClosestInputs = Pct < 0.5f ? &TypedFrom : &TypedTo;
	RotationMode = ClosestInputs->RotationMode;
	Gait = ClosestInputs->Gait;
	MovementDirection = ClosestInputs->MovementDirection;
	WantsToCrouch = ClosestInputs->WantsToCrouch;

	// 연속 값은 선형 보간
	RotationOffset = FMath::Lerp(TypedFrom.RotationOffset, TypedTo.RotationOffset, Pct);
	ControlRotationRate = FMath::Lerp(TypedFrom.ControlRotationRate, TypedTo.ControlRotationRate, Pct);
}

void FMoverCustomInputs::Merge(const FMoverDataStructBase& From)
{
	const FMoverCustomInputs& TypedFrom = static_cast<const FMoverCustomInputs&>(From);

	WantsToCrouch |= TypedFrom.WantsToCrouch;
}

void FMoverCustomInputs::Decay(float DecayAmount)
{
	DecayAmount *= 0.02;

	// 연속 값들을 점진적으로 0에 수렴시킴
	RotationOffset *= (1.0f - DecayAmount);
	ControlRotationRate *= (1.0f - DecayAmount);
}
