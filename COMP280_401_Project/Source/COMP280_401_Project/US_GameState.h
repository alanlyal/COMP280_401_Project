// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "US_GameState.generated.h"

/**
 * 
 */
UCLASS()
class COMP280_401_PROJECT_API AUS_GameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	UPROPERTY(ReplicatedUsing = OnRep_TotalScore, BlueprintReadOnly, Category = "Score")
	int32 TotalScore = 0;

	UPROPERTY(ReplicatedUsing = OnRep_GameOver, BlueprintReadOnly, Category = "Match")
	bool bIsVictory = false;

	UPROPERTY(ReplicatedUsing = OnRep_GameOver, BlueprintReadOnly, Category = "Match")
	bool bIsDefeat = false;

	UFUNCTION()
	void OnRep_TotalScore();

	UFUNCTION()
	void OnRep_GameOver();

	void AddTotalScore(int32 Points);
	void CheckAllPlayersDead();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
