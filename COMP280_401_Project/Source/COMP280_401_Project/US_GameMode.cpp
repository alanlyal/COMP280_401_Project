// Fill out your copyright notice in the Description page of Project Settings.


#include "US_PlayerController.h"
#include "US_PlayerState.h"
#include "UObject/ConstructorHelpers.h"
#include "US_GameMode.h"
#include "US_GameState.h"
AUS_GameMode :: AUS_GameMode()
{
	PlayerStateClass = AUS_PlayerState::StaticClass();
	PlayerControllerClass = AUS_PlayerController::StaticClass();
	GameStateClass = AUS_GameState::StaticClass();

	static ConstructorHelpers::FClassFinder< APawn > PlayerPawnBPClass(TEXT("/Game/Blueprints/BP_Player"));
	if (PlayerPawnBPClass.Class != nullptr)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}

}
