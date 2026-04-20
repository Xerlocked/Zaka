// Copyright Zaka Project. All Rights Reserved.

#include "Characters/ZakaPlayerCharacter.h"
#include "EnhancedInputSubsystems.h"
#include "Camera/CameraComponent.h"
#include "DefaultMovementSet/CharacterMoverComponent.h"
#include "Framework/ZakaTraverseComponent.h"
#include "GameFramework/SpringArmComponent.h"

AZakaPlayerCharacter::AZakaPlayerCharacter() : CachedMoveInput(FVector2D::ZeroVector) , bIsJumpPressed(false)
{
	// 카메라가 컨트롤러 회전을 직접 따라가지 않도록 설정
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Spring Arm
	SpringArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComponent"));
	SpringArmComponent->SetupAttachment(RootComponent);
	SpringArmComponent->TargetArmLength = DefaultArmLength;
	SpringArmComponent->SocketOffset = FVector(0.0, 0.0, DefaultSocketOffsetZ);
	SpringArmComponent->bUsePawnControlRotation = true;

	// Camera
	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComponent->SetupAttachment(SpringArmComponent);
	CameraComponent->bUsePawnControlRotation = false;
	
	// Mover
	Mover = CreateDefaultSubobject<UCharacterMoverComponent>(TEXT("Mover"));
}

void AZakaPlayerCharacter::SetupInput()
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
			{
				if (DefaultMappingContext)
				{
					Subsystem->AddMappingContext(DefaultMappingContext, 0);
				}
			}
		}
	}
}

EMoverMovementMode AZakaPlayerCharacter::GetCurrentMovementMode() const
{
	return *MovementModeMap.Find(GetMover()->GetMovementModeName());
}

FTraversalCheckInputs AZakaPlayerCharacter::GetTraversalCheckInputs() const
{
	const EMoverMovementMode CurrentMode = GetCurrentMovementMode();
	FTraversalCheckInputs Inputs;
	
	switch (CurrentMode)
	{
		case EMoverMovementMode::OnGround:
		case EMoverMovementMode::Sliding:
		case EMoverMovementMode::Traversing:
			const FVector Velocity = GetMover()->GetVelocity();
			if (Velocity.Size2D() > 50.f)
			{
				Inputs.TraceForwardDirection = Velocity.GetSafeNormal();
			}
			else
			{
				Inputs.TraceForwardDirection = GetMover()->GetTargetOrientation().Vector();
			}

			const FVector RotateVector = GetActorRotation().Quaternion().UnrotateVector(Velocity);
			Inputs.TraceForwardDistance = FMath::GetMappedRangeValueClamped(FVector2D(0.f, 375.f), FVector2D(75.f, 300.f), RotateVector.X);
			Inputs.TraceRadius = 30.f;
			Inputs.TraceHalfHeight = 60.f;
		break;
		
		case EMoverMovementMode::InAir:
			FVector MoveInput = MoverDefaultInputsPostSim.GetMoveInput();
			if (MoveInput != FVector::ZeroVector)
			{
				Inputs.TraceForwardDirection = MoveInput.GetSafeNormal();	
			}
			else
			{
				Inputs.TraceForwardDirection = GetActorForwardVector();
			}
		
			Inputs.TraceEndOffset = FVector(0.f, 0.f, 50.f);
			Inputs.TraceForwardDistance = 75.f;
			Inputs.TraceRadius = 30.f;
			Inputs.TraceHalfHeight = 86.f;
		break;
	}
	
	return Inputs;
}

void AZakaPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	Mover->OnMovementModeChanged.AddDynamic(this, &AZakaPlayerCharacter::OnMovementModeChanged);
	Mover->OnPreSimulationTick.AddDynamic(this, &AZakaPlayerCharacter::OnPreSimulateTick);
	
	MeshComponent->AddTickPrerequisiteComponent(Mover);
	MeshComponent->AddTickPrerequisiteActor(this);
	
	MoverDefaultInputsPreSim.OrientationIntent = GetActorForwardVector();
}

void AZakaPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	
	Mover->OnMovementModeChanged.RemoveAll(this);
}

void AZakaPlayerCharacter::OnMovementModeChanged(const FName& PreviousMovementModeName, const FName& NewMovementModeName)
{
	const EMoverMovementMode PreviousMode = *MovementModeMap.Find(PreviousMovementModeName);
	const EMoverMovementMode NewMode = *MovementModeMap.Find(NewMovementModeName);

	switch (NewMode)
	{
		case EMoverMovementMode::OnGround:
		break;
		
		case EMoverMovementMode::Sliding:
		break;
		
		case EMoverMovementMode::Traversing:
		break;
		
		case EMoverMovementMode::InAir:
			if (Mover->IsCrouching())
			{
				PlayerInputState.bWantsToCrouch = false;
				Mover->UnCrouch();
			}
		break;
	}

	switch (PreviousMode)
	{
		case EMoverMovementMode::OnGround:
		break;
		
		case EMoverMovementMode::Sliding:
			if (PlayerInputState.bWantsToSprint)
			{
				PlayerInputState.bWantsToCrouch = false;
			}
		break;
		
		case EMoverMovementMode::Traversing:
		break;
		
		case EMoverMovementMode::InAir:
		break;
	}
}

void AZakaPlayerCharacter::OnPreSimulateTick(const FMoverTimeStep& TimeStep, const FMoverInputCmdContext& InputCmd)
{
	if (const FMoverCustomInputs* CustomInputs = InputCmd.InputCollection.FindDataByType<FMoverCustomInputs>())
	{
		if (CustomInputs->WantsToCrouch)
		{
			Mover->Crouch();
		}
		else
		{
			Mover->UnCrouch();
		}
	}
}

FCharacterPropertiesForTraversal AZakaPlayerCharacter::GetPropertiesForTraversal() const
{
	return FCharacterPropertiesForTraversal();
}

UCharacterMoverComponent* AZakaPlayerCharacter::GetMover() const
{
	return Mover;
}
