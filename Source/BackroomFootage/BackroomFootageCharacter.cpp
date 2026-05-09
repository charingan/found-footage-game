// Copyright Epic Games, Inc. All Rights Reserved.

#include "BackroomFootageCharacter.h"
#include "BackroomFootageProjectile.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/LocalPlayer.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/PawnNoiseEmitterComponent.h"
#include "FlashlightItem.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

//////////////////////////////////////////////////////////////////////////
// ABackroomFootageCharacter

ABackroomFootageCharacter::ABackroomFootageCharacter()
{
    // Set size for collision capsule
    GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
    PrimaryActorTick.bCanEverTick = true;

    // Controller drives rotation
    bUseControllerRotationYaw = true;
    bUseControllerRotationPitch = true;
    bUseControllerRotationRoll = false;

    // Movement should NOT rotate character
    GetCharacterMovement()->bOrientRotationToMovement = false;

    CameraPhysicsBody = CreateDefaultSubobject<UBoxComponent>(TEXT("CameraPhysicsBody"));
    CameraPhysicsBody->SetupAttachment(GetCapsuleComponent());

    CameraPhysicsBody->SetBoxExtent(FVector(10.f, 10.f, 10.f));
    CameraPhysicsBody->SetSimulatePhysics(false);
    CameraPhysicsBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CameraPhysicsBody->SetCollisionProfileName(TEXT("PhysicsActor"));

    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(CameraPhysicsBody);
    SpringArm->bUsePawnControlRotation = true;
    SpringArm->TargetArmLength = 0.f;
    SpringArm->bDoCollisionTest = false;

    FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    FirstPersonCameraComponent->SetupAttachment(SpringArm);
    FirstPersonCameraComponent->bUsePawnControlRotation = false;
    FirstPersonCameraComponent->SetRelativeRotation(FRotator::ZeroRotator);

    bWantsToZoom = false;
    DefaultFOV = 100.f;
    ZoomedFOV = 40.f;
    ZoomInterpSpeed = 10.f;

    FlashlightHolder = CreateDefaultSubobject<USceneComponent>(TEXT("FlashlightHolder"));
    FlashlightHolder->SetupAttachment(SpringArm);                     // attach to camera
    FlashlightHolder->SetRelativeLocation(FVector(20.f, 10.f, -5.f)); // tweak to your liking
    FlashlightHolder->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));

    // Create a mesh component that will be used when being viewed from a '1st person' view (when controlling this pawn)
    Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh1P"));
    Mesh1P->SetOnlyOwnerSee(true);
    Mesh1P->SetupAttachment(FirstPersonCameraComponent);
    Mesh1P->bCastDynamicShadow = false;
    Mesh1P->CastShadow = false;
    Mesh1P->SetRelativeLocation(FVector(-30.f, 0.f, -150.f));

    AmbientAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("AmbientAudio"));
    AmbientAudioComponent->SetupAttachment(RootComponent);
    AmbientAudioComponent->bAutoActivate = false; // Don't play immediately unless you want it
    AmbientAudioComponent->bIsUISound = false;    // Make sure it's treated as world sound

    NoiseEmitter = CreateDefaultSubobject<UPawnNoiseEmitterComponent>(TEXT("NoiseEmitter"));

    FootstepAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("FootstepAudioComp"));
    FootstepAudioComponent->bAutoActivate = false; // don’t play automatically
    FootstepAudioComponent->SetupAttachment(RootComponent);

    HeldFlashlight = nullptr;
    NearbyFlashlight = nullptr;
}

//////////////////////////////////////////////////////////////////////////// Input

void ABackroomFootageCharacter::NotifyControllerChanged()
{
    Super::NotifyControllerChanged();

    // Add Input Mapping Context
    if (APlayerController *PlayerController = Cast<APlayerController>(Controller))
    {
        if (UEnhancedInputLocalPlayerSubsystem *Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
        {
            Subsystem->AddMappingContext(DefaultMappingContext, 0);
        }
    }
}

void ABackroomFootageCharacter::SetupPlayerInputComponent(UInputComponent *PlayerInputComponent)
{
    // Set up action bindings
    if (UEnhancedInputComponent *EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        EnhancedInputComponent->BindAction(
            JumpAction,
            ETriggerEvent::Started,
            this,
            &ACharacter::Jump);

        EnhancedInputComponent->BindAction(
            JumpAction,
            ETriggerEvent::Completed,
            this,
            &ACharacter::StopJumping);

        // Move
        EnhancedInputComponent->BindAction(
            MoveAction,
            ETriggerEvent::Triggered,
            this,
            &ABackroomFootageCharacter::Move);

        // Look
        EnhancedInputComponent->BindAction(
            LookAction,
            ETriggerEvent::Triggered,
            this,
            &ABackroomFootageCharacter::Look);

        // Sprint
        EnhancedInputComponent->BindAction(
            SprintAction,
            ETriggerEvent::Started,
            this,
            &ABackroomFootageCharacter::StartSprint);

        EnhancedInputComponent->BindAction(
            SprintAction,
            ETriggerEvent::Completed,
            this,
            &ABackroomFootageCharacter::StopSprint);

        // Zoom
        EnhancedInputComponent->BindAction(
            ZoomAction,
            ETriggerEvent::Started,
            this,
            &ABackroomFootageCharacter::StartZoom);

        EnhancedInputComponent->BindAction(
            ZoomAction,
            ETriggerEvent::Completed,
            this,
            &ABackroomFootageCharacter::StopZoom);

        // Pickup flashlight
        EnhancedInputComponent->BindAction(
            PickupAction,
            ETriggerEvent::Triggered,
            this,
            &ABackroomFootageCharacter::PickupFlashlight);

        // Toggle flashlight
        EnhancedInputComponent->BindAction(
            FlashlightToggleAction,
            ETriggerEvent::Triggered,
            this,
            &ABackroomFootageCharacter::ToggleFlashlight);
    }
    else
    {
        UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
    }
}

void ABackroomFootageCharacter::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Warning, TEXT("CameraPhysicsBody valid: %s"),
           CameraPhysicsBody ? TEXT("YES") : TEXT("NO"));

    CurrentStamina = MaxStamina;

    FirstPersonCameraComponent->SetFieldOfView(DefaultFOV);

    BaseCameraHeight = FirstPersonCameraComponent->GetRelativeLocation().Z;

    if (AmbientSound)
    {
        AmbientAudioComponent->SetSound(AmbientSound);
        AmbientAudioComponent->Play(); // Start playing on begin play
    }

    if (StaminaWidgetClass) // We'll set this from Blueprint
    {
        UUserWidget *StaminaWidget = CreateWidget<UUserWidget>(GetWorld(), StaminaWidgetClass);
        if (StaminaWidget)
        {
            StaminaWidget->AddToViewport();
        }
    }

    if (PickupWidgetClass)
    {
        PickupWidget = CreateWidget<UUserWidget>(
            GetWorld(),
            PickupWidgetClass);

        if (PickupWidget)
        {
            PickupWidget->AddToViewport();
            PickupWidget->SetVisibility(ESlateVisibility::Hidden);
        }
    }
}

void ABackroomFootageCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    float TargetFOV = bWantsToZoom ? ZoomedFOV : DefaultFOV;
    float NewFOV = FMath::FInterpTo(FirstPersonCameraComponent->FieldOfView, TargetFOV, DeltaTime, ZoomInterpSpeed);
    FirstPersonCameraComponent->SetFieldOfView(NewFOV);

    FRotator TargetRot = GetControlRotation(); // or camera rotation
    FRotator CurrentRot = FlashlightHolder->GetComponentRotation();

    FlashlightHolder->SetWorldRotation(
        FMath::RInterpTo(CurrentRot, TargetRot, DeltaTime, 12.f));

    // test

    FVector Velocity = GetVelocity();
    float Speed = Velocity.Size();

    if (Speed > 0.1f && GetCharacterMovement()->IsMovingOnGround())
    {
        // Update timer
        BobTimer += DeltaTime * HeadBobFrequency * (Speed / GetCharacterMovement()->MaxWalkSpeed);

        // Vertical bob (up/down)
        BobOffset = FMath::Sin(BobTimer) * VerticalBobAmplitude;

        // Horizontal bob (left/right)
        HorizontalBobOffset = FMath::Sin(BobTimer + HorizontalBobPhase) * HorizontalBobAmplitude;

        // Apply to camera
        FVector CameraLocation = FirstPersonCameraComponent->GetRelativeLocation();
        CameraLocation.Z = BaseCameraHeight + BobOffset;
        CameraLocation.Y = HorizontalBobOffset; // left-right movement
        FirstPersonCameraComponent->SetRelativeLocation(CameraLocation);
        LastBobValue = BobOffset;
    }
    else
    {
        // Smoothly reset
        FVector CameraLocation = FirstPersonCameraComponent->GetRelativeLocation();
        CameraLocation.Z = FMath::FInterpTo(CameraLocation.Z, BaseCameraHeight, DeltaTime, 5.f);
        CameraLocation.Y = FMath::FInterpTo(CameraLocation.Y, 0.f, DeltaTime, 5.f);
        FirstPersonCameraComponent->SetRelativeLocation(CameraLocation);

        BobTimer = 0.f;
        LastBobValue = 0.f;
        HorizontalBobOffset = 0.f;
    }

    // end test

    StaminaDrain(DeltaTime);
    UpdateCameraTilt(DeltaTime);
    CheckForPickup();
    // footsteps

    Velocity.Z = 0; // ignore vertical movement

    if (Velocity.Size() > 0.f)
    {
        StartFootsteps();
    }
    else
    {
        StopFootsteps();
    }

    // camerafall

    if (bCameraFollowPhysics && CameraPhysicsBody)
    {
        UE_LOG(LogTemp, Warning, TEXT("Tick camera fall"));
        FirstPersonCameraComponent->SetWorldLocation(
            CameraPhysicsBody->GetComponentLocation());
    }
}

void ABackroomFootageCharacter::UpdateCameraTilt(float DeltaTime)
{
    if (!FirstPersonCameraComponent)
        return;

    float TargetRoll = CameraTiltInput * MaxCameraRoll;

    // Smooth towards target
    CurrentCameraRoll = FMath::FInterpTo(
        CurrentCameraRoll,
        TargetRoll,
        DeltaTime,
        CameraTiltSpeed);

    // 🔒 Clamp HERE (this line)
    CurrentCameraRoll = FMath::Clamp(
        CurrentCameraRoll,
        -MaxCameraRoll,
        MaxCameraRoll);

    // Apply roll ONLY
    FRotator CameraRot = FirstPersonCameraComponent->GetRelativeRotation();
    CameraRot.Roll = CurrentCameraRoll;
    FirstPersonCameraComponent->SetRelativeRotation(CameraRot);
}

void ABackroomFootageCharacter::StartZoom()
{
    bWantsToZoom = true;

    if (ZoomInSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, ZoomInSound, GetActorLocation());
    }
}

void ABackroomFootageCharacter::StopZoom()
{
    bWantsToZoom = false;

    if (ZoomOutSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, ZoomOutSound, GetActorLocation());
    }
}

void ABackroomFootageCharacter::Move(const FInputActionValue &Value)
{
    // input is a Vector2D
    FVector2D MovementVector = Value.Get<FVector2D>();

    if (Controller != nullptr)
    {
        // add movement
        AddMovementInput(GetActorForwardVector(), MovementVector.Y);
        AddMovementInput(GetActorRightVector(), MovementVector.X);
    }
}

void ABackroomFootageCharacter::Look(const FInputActionValue &Value)
{
    // input is a Vector2D
    FVector2D LookAxisVector = Value.Get<FVector2D>();

    if (Controller != nullptr)
    {
        // add yaw and pitch input to controller
        AddControllerYawInput(LookAxisVector.X);
        AddControllerPitchInput(LookAxisVector.Y);
    }

    CameraTiltInput = LookAxisVector.X;
}

void ABackroomFootageCharacter::StartSprint()
{
    // if (CurrentStamina > 0.f)
    // {
    //     bIsSprinting = true;
    //     GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
    // }
    if (CurrentStamina > 0.f)
    {
        bIsSprinting = true;
        GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;

        // Report noise so AI can hear
        if (NoiseEmitter)
        {
            MakeNoise(1.0f, this, GetActorLocation()); // Loud noise
        }
    }
}

void ABackroomFootageCharacter::StopSprint()
{
    // bIsSprinting = false;
    // GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    bIsSprinting = false;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

    // Optional: make softer noise when stopping
    if (NoiseEmitter)
    {
        MakeNoise(0.3f, this, GetActorLocation()); // Small noise
    }
}

void ABackroomFootageCharacter::StaminaDrain(float DeltaTime)
{
    if (bIsSprinting && CurrentStamina > 0.f)
    {
        CurrentStamina -= StaminaDrainRate * DeltaTime;

        if (CurrentStamina <= 0.f)
        {
            CurrentStamina = 0.f;
            StopSprint(); // auto stop
        }
    }
    else
    {
        if (CurrentStamina < MaxStamina)
        {
            CurrentStamina += StaminaRecoveryRate * DeltaTime;
            CurrentStamina = FMath::Clamp(CurrentStamina, 0.f, MaxStamina);
        }
    }
}

float ABackroomFootageCharacter::GetStaminaPercent() const
{
    return CurrentStamina / MaxStamina;
}

void ABackroomFootageCharacter::PlayFootstep()
{
    if (!GetCharacterMovement() || !FootstepAudioComponent)
        return;

    float Speed = GetVelocity().Size();

    // Threshold for considering the character stopped
    const float StopThreshold = 10.f;

    // Fade out instead of stopping immediately
    if (Speed < StopThreshold)
    {
        if (FootstepAudioComponent->IsPlaying())
        {
            FootstepAudioComponent->FadeOut(0.3f, 0.f); // 0.3s fade for natural echo
        }
        bWasRunning = false;
        return;
    }

    // Determine running vs walking
    bool bIsRunning = Speed >= 350.f;
    USoundBase *SoundToPlay = bIsRunning ? RunFootstepSound : WalkFootstepSound;

    if (!SoundToPlay)
        return;

    // Only change sound if needed
    if (bIsRunning != bWasRunning ||
        FootstepAudioComponent->GetSound() != SoundToPlay ||
        !FootstepAudioComponent->IsPlaying())
    {
        FootstepAudioComponent->Stop(); // optional, stops current sound cleanly
        FootstepAudioComponent->SetSound(SoundToPlay);
        FootstepAudioComponent->Play();
    }

    bWasRunning = bIsRunning;
}

void ABackroomFootageCharacter::StartFootsteps()
{
    if (bIsFootstepPlaying)
        return;

    bIsFootstepPlaying = true;
    GetWorldTimerManager().SetTimer(FootstepTimer, this, &ABackroomFootageCharacter::PlayFootstep, 0.5f, true);
}

void ABackroomFootageCharacter::StopFootsteps()
{
    if (!bIsFootstepPlaying)
        return;

    bIsFootstepPlaying = false;
    GetWorldTimerManager().ClearTimer(FootstepTimer);

    if (FootstepAudioComponent && FootstepAudioComponent->IsPlaying())
    {
        FootstepAudioComponent->Stop();
    }
}

void ABackroomFootageCharacter::ToggleFlashlight()
{
    if (HeldFlashlight)
    {
        HeldFlashlight->ToggleFlashlight();
    }
}

bool ABackroomFootageCharacter::GetLookedAtFlashlight(AFlashlightItem *&OutFlashlight)
{
    FVector Start = GetFirstPersonCameraComponent()->GetComponentLocation();
    FVector Forward = GetFirstPersonCameraComponent()->GetForwardVector();
    FVector End = Start + Forward * FlashlightPickupRange; // 500 units reach

    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);

    DrawDebugLine(GetWorld(), Start, End, FColor::Green, false, 1.f, 0, 2.f);

    bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

    if (bHit && Hit.GetActor())
    {
        if (AFlashlightItem *Flashlight = Cast<AFlashlightItem>(Hit.GetActor()))
        {
            OutFlashlight = Flashlight;
            return true;
        }
    }

    OutFlashlight = nullptr;
    return false;
}

void ABackroomFootageCharacter::PickupFlashlight()
{
    if (HeldFlashlight)
        return; // Already holding

    AFlashlightItem *Flashlight = nullptr;
    if (GetLookedAtFlashlight(Flashlight))
    {
        HeldFlashlight = Flashlight;

        HeldFlashlight->bIsPickedUp = true;

        HeldFlashlight->FlashlightMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        HeldFlashlight->FlashlightMesh->SetSimulatePhysics(false);
        HeldFlashlight->bIsOn = false;
        HeldFlashlight->FlashlightLight->SetVisibility(false);

        HeldFlashlight->AttachToComponent(
            FlashlightHolder,
            FAttachmentTransformRules::SnapToTargetIncludingScale);

        UE_LOG(LogTemp, Warning, TEXT("Picked up flashlight: %s"), *HeldFlashlight->GetName());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("No flashlight in sight"));
    }
}

void ABackroomFootageCharacter::CheckForPickup()
{
    FVector Start = FirstPersonCameraComponent->GetComponentLocation();
    FVector End = Start + (FirstPersonCameraComponent->GetForwardVector() * 250.f);

    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);

    bool bHit = GetWorld()->LineTraceSingleByChannel(
        Hit,
        Start,
        End,
        ECC_Visibility,
        Params);

    bool bShowPickup = false;
    NearbyFlashlight = nullptr;

    if (bHit)
    {
        if (AFlashlightItem *Flashlight = Cast<AFlashlightItem>(Hit.GetActor()))
        {
            if (!Flashlight->bIsPickedUp)
            {
                UE_LOG(LogTemp, Warning, TEXT("Not picked up"));

                NearbyFlashlight = Flashlight;
                bShowPickup = true;
            }
        }
    }

    if (PickupWidget)
    {
        UE_LOG(LogTemp, Warning, TEXT("Icon"));

        PickupWidget->SetVisibility(
            bShowPickup ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
    }
}

void ABackroomFootageCharacter::StartCameraFall()
{
    UE_LOG(LogTemp, Warning, TEXT("Start-StartCameraFall"));
    if (!FirstPersonCameraComponent || !CameraPhysicsBody)
        return;

    UE_LOG(LogTemp, Warning, TEXT("Mid-StartCameraFall"));

    // Disable player control & movement
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // Disable spring arm completely
    SpringArm->Deactivate();
    SpringArm->bDoCollisionTest = false;
    SpringArm->bEnableCameraLag = false;

    // Detach physics body from character
    CameraPhysicsBody->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);

    // Move physics body to camera position
    CameraPhysicsBody->SetWorldLocation(FirstPersonCameraComponent->GetComponentLocation());

    // Enable physics
    CameraPhysicsBody->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    CameraPhysicsBody->SetSimulatePhysics(true);

    // Mark camera as following physics
    bCameraFollowPhysics = true;

    // Optional impulse
    CameraPhysicsBody->AddImpulse(
        GetActorForwardVector() * 200.f + FVector(0, 0, 150.f),
        NAME_None,
        true);
}