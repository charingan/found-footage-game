// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/SphereComponent.h"
#include "Sound/SoundBase.h"
#include "FlashlightItem.generated.h"

UCLASS()
class BACKROOMFOOTAGE_API AFlashlightItem : public AActor
{
	GENERATED_BODY()

public:
	AFlashlightItem();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	// Components
	UPROPERTY(VisibleAnywhere)
	USceneComponent *RootScene;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent *FlashlightMesh;

	UPROPERTY(VisibleAnywhere)
	USpotLightComponent *FlashlightLight;

	UPROPERTY(VisibleAnywhere)
	USphereComponent *PickupCollision;

	// Flashlight logic
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxBattery = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	float CurrentBattery;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DrainRate = 5.f;

	UPROPERTY(VisibleAnywhere)
	bool bIsOn = false;

	UPROPERTY()
	bool bIsDead = false; // battery empty

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	bool bIsPickedUp;

	void PickupFlashlight();
	void ToggleFlashlight();

	UPROPERTY(EditDefaultsOnly, Category = "Flashlight|Audio")
	USoundBase *ToggleSound;
};
