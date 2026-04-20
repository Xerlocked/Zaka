// Copyright Zaka Project. All Rights Reserved.

#include "Characters/ZakaPlayerCharacter.h"

#include "EnhancedInputSubsystems.h"
#include "MotionWarpingComponent.h"
#include "Camera/CameraComponent.h"
#include "DefaultMovementSet/CharacterMoverComponent.h"
#include "Framework/ZakaTraverseComponent.h"
#include "GameFramework/SpringArmComponent.h"

AZakaPlayerCharacter::AZakaPlayerCharacter()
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
	
	// MotionWarp
	MotionWarpingComponent = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarpingComponent"));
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

void AZakaPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	CacheInputsFromMover();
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



void AZakaPlayerCharacter::OnMovementModeChanged(const FName& PreviousMovementModeName, const FName& NewMovementModeName)
{
	EMoverMovementMode* PreviousModePtr = MovementModeMap.Find(PreviousMovementModeName);
	EMoverMovementMode* NewModePtr = MovementModeMap.Find(NewMovementModeName);

	if (NewModePtr)
	{
		switch (*NewModePtr)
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
	}
	
	if (PreviousModePtr)
	{
		switch (*PreviousModePtr)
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

void AZakaPlayerCharacter::GetPropertiesForTraversal(FCharacterPropertiesForTraversal& OutProperty) const
{
	OutProperty.Capsule = CapsuleComponent;
	OutProperty.Mesh = MeshComponent;
	OutProperty.MotionWarping = MotionWarpingComponent;
	OutProperty.MovementMode = GetCurrentMovementMode();
	OutProperty.Gait = MoverCustomInputsPostSim.Gait;
	OutProperty.Speed = Mover->GetVelocity().Size2D();
}

UCharacterMoverComponent* AZakaPlayerCharacter::GetMover() const
{
	return Mover;
}

void AZakaPlayerCharacter::ProduceInput_Implementation(int32 SimTimeMs, FMoverInputCmdContext& InputCmdResult)
{
	// This row sets various members of both the Character Default Inputs struct 
	// (provided by Mover and used in many default movement modes) and the MoverCustomInputs struct,
	// which is a User Defined Struct made for this project. 
	// Since some inputs are set using the value of other inputs, the order they are set in matters.
	
	// Set the Direction Input using the player or AI controller's desired movement direction.
	MoverDefaultInputsPreSim.SetMoveInput(EMoveInputType::DirectionalIntent, Execute_GetMoveInput(this));
	
	// Set the Aiming Rotation and jump input state.
	MoverDefaultInputsPreSim.ControlRotation = Execute_GetAimingRotation(this);
	MoverDefaultInputsPreSim.bIsJumpJustPressed = bIsJumpPressed;
	
	// Set the Rotation Mode, which describes the overall behavior of rotation.
	MoverCustomInputsPreSim.RotationMode = Execute_GetRotationMode(this);
	
	// Set the Orientation Intent, which is based on the Rotation Mode and the current movement mode
	MoverDefaultInputsPreSim.OrientationIntent = Execute_GetOrientationIntent(this);
	
	// Set the Gait, which is also affected by the rotation mode, the control rotation rate 
	// (used in BP_MovementMode_Walking to prevent under-rotation when turning the camera quickly while strafing), 
	// and the players desired crouch state.
	MoverCustomInputsPreSim.Gait = Execute_GetGait(this);
	MoverCustomInputsPreSim.ControlRotationRate = ControlRotationRate;
	MoverCustomInputsPreSim.WantsToCrouch = PlayerInputState.bWantsToCrouch;
	
	// Finally, set the Movement Direction and Rotation Offset, 
	// which are responsible for handling robust rotational offsets during the strafe and aim rotation modes.
	GetMovementDirectionAndOffset(MoverCustomInputsPreSim.MovementDirection, MoverCustomInputsPreSim.RotationOffset);
	
	// This row is where both the Character Default Inputs and MoverCustomInputs are 
	// added to the input collection (cached as a local variable) before being added to the Mover Input Cmd Context.
	InputCmdResult.InputCollection.AddDataByCopy(MoverDefaultInputsPreSim.Clone());
	InputCmdResult.InputCollection.AddDataByCopy(MoverCustomInputsPreSim.Clone());
}

void AZakaPlayerCharacter::CacheInputsFromMover()
{
	MoverDefaultInputsPostSim = *Mover->GetLastInputCmd().InputCollection.FindDataByType<FCharacterDefaultInputs>();
	MoverCustomInputsPostSim = *Mover->GetLastInputCmd().InputCollection.FindDataByType<FMoverCustomInputs>();
}

void AZakaPlayerCharacter::GetMovementDirectionAndOffset(EMovementDirection& OutDirection, float& OutOffset) const
{
	
}
