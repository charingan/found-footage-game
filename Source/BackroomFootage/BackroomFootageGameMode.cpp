// Copyright Epic Games, Inc. All Rights Reserved.

#include "BackroomFootageGameMode.h"
#include "BackroomFootageCharacter.h"
#include "UObject/ConstructorHelpers.h"

ABackroomFootageGameMode::ABackroomFootageGameMode()
	: Super()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnClassFinder(TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter"));
	DefaultPawnClass = PlayerPawnClassFinder.Class;

}
