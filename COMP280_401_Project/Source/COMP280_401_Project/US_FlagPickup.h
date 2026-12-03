// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "US_FlagPickup.generated.h"

UCLASS()
class COMP280_401_PROJECT_API AUS_FlagPickup : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AUS_FlagPickup();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Flag")
	TObjectPtr<class UStaticMeshComponent> FlagMesh;

	UPROPERTY(VisibleAnywhere, Category = "Flag")
	TObjectPtr<class USphereComponent> Collision;

	//Time to Pick Up Flag
	UPROPERTY(EditAnywhere, Category = "Flag")
	float PickupTime = 3.0f;

	//Capure Countdown
	UPROPERTY(Replicated)
	float CaptureEndTime = 0.f;

	FTransform OriginalTransform;
	FTimerHandle PickupTimer;

	UPROPERTY()
	TObjectPtr<class AUs_Player> OverlappingPlayer;

	UPROPERTY(ReplicatedUsing = OnRep_FlagCarrier)
	TObjectPtr<class AUs_Player> FlagCarrier;

	UFUNCTION()
	void OnRep_FlagCarrier();

	void PickupFlag();

public:	
	UFUNCTION()
	//Player Starts Picking Up
	void OnBeginOverlap(AActor* OverlappedActor, AActor* OtherActor);

	UFUNCTION()
	//Player Exits Pickup Zone
	void OnEndOverlap(AActor* OverlappedActor, AActor* OtherActor);

	UFUNCTION(BlueprintPure, Category = "Flag")
	float GetCaptureTimeRemaining() const;

	//Reset Flag Position
	void ResetFlag();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	FORCEINLINE bool IsBeingCarried() const
	{
		return FlagCarrier != nullptr;
	}
};
