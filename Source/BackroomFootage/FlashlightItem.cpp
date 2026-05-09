// Fill out your copyright notice in the Description page of Project Settings.

#include "FlashlightItem.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AFlashlightItem::AFlashlightItem()
{
	PrimaryActorTick.bCanEverTick = true;

	// Root scene
	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootScene;

	// Static mesh
	FlashlightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FlashlightMesh"));
	FlashlightMesh->SetupAttachment(RootScene);
	// FlashlightMesh->SetUsingAbsoluteRotation(true);
	// FlashlightMesh->SetRelativeRotation(FRotator(-10.f, 0.f, 0.f));

	// SpotLight
	FlashlightLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("FlashlightLight"));
	FlashlightLight->SetupAttachment(FlashlightMesh);
	FlashlightLight->SetIntensity(5000.f);
	FlashlightLight->SetAttenuationRadius(1000.f);
	FlashlightLight->SetInnerConeAngle(25.f);
	FlashlightLight->SetOuterConeAngle(35.f);
	FlashlightLight->SetVisibility(true);

	// Pickup collision
	PickupCollision = CreateDefaultSubobject<USphereComponent>(TEXT("PickupCollision"));
	PickupCollision->SetupAttachment(RootScene);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupCollision->SetCollisionResponseToAllChannels(ECR_Overlap);
	PickupCollision->SetSphereRadius(50.f);
	PickupCollision->SetCollisionProfileName(TEXT("OverlapAll"));

	// Battery
	CurrentBattery = MaxBattery;
}

// Called when the game starts or when spawned
void AFlashlightItem::BeginPlay()
{
	Super::BeginPlay();
}

// Called every frame
void AFlashlightItem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsOn && CurrentBattery > 0)
	{
		CurrentBattery -= DrainRate * DeltaTime;

		if (CurrentBattery <= 0)
		{
			CurrentBattery = 0;
			bIsOn = false;	// turn off flashlight
			bIsDead = true; // prevent toggling
			FlashlightLight->SetVisibility(false);
		}
	}
}

void AFlashlightItem::ToggleFlashlight()
{
	if (CurrentBattery <= 0 || bIsDead)
		return; // prevent toggling if battery empty

	bIsOn = !bIsOn;
	FlashlightLight->SetVisibility(bIsOn);

	if (ToggleSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			ToggleSound,
			GetActorLocation());
	}
}
