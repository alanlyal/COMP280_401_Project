// Fill out your copyright notice in the Description page of Project Settings.


#include "US_GameState.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Us_Player.h"

void AUS_GameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AUS_GameState, TotalScore);
	DOREPLIFETIME(AUS_GameState, SharedLives);
	DOREPLIFETIME(AUS_GameState, bIsVictory);
	DOREPLIFETIME(AUS_GameState, bIsDefeat);
}

void AUS_GameState::AddTotalScore(int32 Points)
{
	if (!HasAuthority()) return;

	TotalScore += Points;
	OnRep_TotalScore();

	if (TotalScore >= 3)
	{
		bIsVictory = true;
		OnRep_GameOver();
	}
}

void AUS_GameState::LoseLife()
{
	if (!HasAuthority() || bIsDefeat || bIsVictory) return;

	SharedLives = FMath::Max(0, SharedLives - 1);
	OnRep_SharedLives();

	if (SharedLives <= 0)
	{
		bIsDefeat = true;

		TArray<AActor*> FoundPlayers;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AUs_Player::StaticClass(), FoundPlayers);
		for (AActor* Actor : FoundPlayers)
		{
			if (AUs_Player* Player = Cast<AUs_Player>(Actor))
			{
				Player->GetCharacterMovement()->DisableMovement();
				Player->SetActorEnableCollision(false);
			}
		}

		OnRep_GameOver();
	}
}

void AUS_GameState::OnRep_TotalScore()
{
	TArray<AActor*> FoundPlayers;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AUs_Player::StaticClass(), FoundPlayers);

	for (AActor* Actor : FoundPlayers)
	{
		if (AUs_Player* Player = Cast<AUs_Player>(Actor))
		{
			Player->Score = TotalScore;
		}
	}
}

void AUS_GameState::OnRep_SharedLives()
{
	TArray<AActor*> FoundPlayers;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AUs_Player::StaticClass(), FoundPlayers);

	for (AActor* Actor : FoundPlayers)
	{
		if (AUs_Player* Player = Cast<AUs_Player>(Actor))
		{
			Player->Lives = SharedLives;
		}
	}
}

void AUS_GameState::OnRep_GameOver()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController())
		{
			if (AUs_Player* LocalPlayer = Cast<AUs_Player>(PC->GetPawn()))
			{
				if (bIsVictory)
				{
					LocalPlayer->OpenVictoryMenu();
				}

				else if (bIsDefeat)
				{
					LocalPlayer->OpenDefeatMenu();
				}
			}
		}
	}
}

