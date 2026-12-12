// Fill out your copyright notice in the Description page of Project Settings.


#include "US_GameState.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "Us_Player.h"

void AUS_GameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AUS_GameState, TotalScore);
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

void AUS_GameState::CheckAllPlayersDead()
{
	if (!HasAuthority()) return;

	TArray<AActor*> FoundPlayers;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AUs_Player::StaticClass(), FoundPlayers);

	bool bAnyPlayerAlive = false;
	for (AActor* Actor : FoundPlayers)
	{
		if (AUs_Player* Player = Cast<AUs_Player>(Actor))
		{
			if (Player->Lives > 0)
			{
				bAnyPlayerAlive = true;
				break;
			}
		}
	}

	if (!bAnyPlayerAlive)
	{
		bIsDefeat = true;
		OnRep_GameOver();
	}
}

void AUS_GameState::OnRep_TotalScore()
{

}

void AUS_GameState::OnRep_GameOver()
{
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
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

