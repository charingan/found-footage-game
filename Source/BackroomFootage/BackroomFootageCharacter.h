// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Components/BoxComponent.h"
#include "Logging/LogMacros.h"
#include "FlashlightItem.h"
#include "Blueprint/UserWidget.h"
#include "BackroomFootageCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS(config = Game)
class ABackroomFootageCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Pawn mesh: 1st person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Mesh, meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent *Mesh1P;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	class USpringArmComponent *SpringArm;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	UCameraComponent *FirstPersonCameraComponent;

	/** MappingContext */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputMappingContext *DefaultMappingContext;

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction *JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction *MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction *SprintAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction *ZoomAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction *PickupAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction *FlashlightToggleAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction *LookAction;

public:
	ABackroomFootageCharacter();

protected:
	/** Called for movement input */
	void Move(const FInputActionValue &Value);

	/** Called for looking input */
	void Look(const FInputActionValue &Value);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:
	// APawn interface
	virtual void NotifyControllerChanged() override;
	virtual void SetupPlayerInputComponent(UInputComponent *InputComponent) override;
	// End of APawn interface

public:
	/** Returns Mesh1P subobject **/
	USkeletalMeshComponent *GetMesh1P() const { return Mesh1P; }
	/** Returns FirstPersonCameraComponent subobject **/
	UCameraComponent *GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

	UPROPERTY(EditAnywhere, Category = "Audio")
	class USoundBase *AmbientSound;

	UPROPERTY()
	class UAudioComponent *AmbientAudioComponent;

	// Footstep sounds
	UPROPERTY(EditAnywhere, Category = "Audio")
	class USoundBase *WalkFootstepSound;

	UPROPERTY(EditAnywhere, Category = "Audio")
	class USoundBase *RunFootstepSound;

	// Footstep timing
	UPROPERTY(EditAnywhere, Category = "Audio")
	float WalkStepInterval = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Audio")
	float RunStepInterval = 0.3f;

	// Internal
	FTimerHandle FootstepTimer;
	bool bIsFootstepPlaying = false;

	bool bWasRunning = false;

	UPROPERTY()
	UAudioComponent *FootstepAudioComponent;

protected:
	void StartFootsteps();
	void StopFootsteps();
	void PlayFootstep();

private:
	// Camera tilt
	float CurrentCameraRoll = 0.f;

	float CameraTiltInput = 0.f;

	UPROPERTY(EditAnywhere, Category = "Camera Tilt")
	float MaxCameraRoll = 8.f;

	UPROPERTY(EditAnywhere, Category = "Camera Tilt")
	float CameraTiltSpeed = 8.f;

	void UpdateCameraTilt(float DeltaTime);

	// Zoom
	bool bWantsToZoom;
	float DefaultFOV;
	float ZoomedFOV;
	float ZoomInterpSpeed;

	UPROPERTY(EditAnywhere, Category = "Zoom")
	USoundBase *ZoomInSound;

	UPROPERTY(EditAnywhere, Category = "Zoom")
	USoundBase *ZoomOutSound;

	void StartZoom();
	void StopZoom();

	// sprint

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (AllowPrivateAccess = "true"))
	float WalkSpeed = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (AllowPrivateAccess = "true"))
	float SprintSpeed = 350.f;

	bool bIsSprinting = false;

	void StartSprint();
	void StopSprint();

	// stamina

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina", meta = (AllowPrivateAccess = "true"))
	float MaxStamina = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stamina", meta = (AllowPrivateAccess = "true"))
	float CurrentStamina;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina", meta = (AllowPrivateAccess = "true"))
	float StaminaDrainRate = 20.f; // per second

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina", meta = (AllowPrivateAccess = "true"))
	float StaminaRecoveryRate = 10.f; // per second

	UFUNCTION(BlueprintCallable, Category = "Stamina", meta = (AllowPrivateAccess = "true"))
	float GetStaminaPercent() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<class UUserWidget> StaminaWidgetClass;

	void StaminaDrain(float DeltaTime);

	float HeadBobAmplitude = 5.f;	// How much the camera moves up/down
	float HeadBobFrequency = 7.f;	// How fast the bob cycles
	float RunningMultiplier = 1.5f; // Optional: faster bob when running
	float BobTimer = 0.f;
	float LastBobValue = 0.f;
	float BobOffset = 0.f;
	float BaseCameraHeight = 64.f;

	// Horizontal (side-to-side) sway
	float HorizontalBobOffset = 0.f;

	// Amplitude for left-right motion
	UPROPERTY(EditAnywhere, Category = "Head Bob")
	float HorizontalBobAmplitude = 2.f; // adjust as needed

	// Vertical amplitude (you already have this)
	UPROPERTY(EditAnywhere, Category = "Head Bob")
	float VerticalBobAmplitude = 5.f; // adjust as needed

	// Optional: Phase offset for horizontal motion to not match exactly vertical
	UPROPERTY(EditAnywhere, Category = "Head Bob")
	float HorizontalBobPhase = PI / 2.f; // 90 degrees offset

	// noise
	class UPawnNoiseEmitterComponent *NoiseEmitter;

	// flashlight

	void ToggleFlashlight();

	UPROPERTY()
	class AFlashlightItem *HeldFlashlight;

	class AFlashlightItem *NearbyFlashlight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight", meta = (AllowPrivateAccess = "true"))
	float FlashlightPickupRange = 500.f;

	bool GetLookedAtFlashlight(AFlashlightItem *&OutFlashlight);

	UPROPERTY(VisibleAnywhere)
	USceneComponent *FlashlightHolder;

	void PickupFlashlight();

	// camera fall

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Death|Camera", meta = (AllowPrivateAccess = "true"))
	UBoxComponent *CameraPhysicsBody;

	UFUNCTION(BlueprintCallable, Category = "Death")
	void StartCameraFall();

	bool bCameraFollowPhysics = false;

	// pick up item icon

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> PickupWidgetClass;

	UPROPERTY()
	UUserWidget *PickupWidget;

	void CheckForPickup();
};
