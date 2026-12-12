 // Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Us_Player.generated.h"

class AUS_FlagPickup;
class UUserWidget;

UCLASS()
class COMP280_401_PROJECT_API AUs_Player : public ACharacter
{
	GENERATED_BODY()

	//camera stuff
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UCameraComponent> FollowCamera;

	//input stuff
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputMappingContext> DefaultMappingContext;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> MoveAction;

	//ui stuff
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> HUDWidgetClass;

	//victory/defeat menu uis

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> VictoryWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> DefeatWidgetClass;

	


public:

	//Flag stuff
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Flag")
	TObjectPtr<AUS_FlagPickup> CarriedFlag;

	UPROPERTY(ReplicatedUsing = OnReplication_Score, VisibleAnywhere, BlueprintReadOnly, Category = "Score")
	int32 Score = 0;

	//life num
	UPROPERTY(ReplicatedUsing = OnReplication_Lives, VisibleAnywhere, BlueprintReadOnly, Category = "Player Stats")
	int Lives = 3;

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Flag")
	TObjectPtr<AUS_FlagPickup> CapturingFlag;

	//Constructor
	AUs_Player();

	//Flag Functions
	void SetCarriedFlag(AUS_FlagPickup* Flag);
	void SetCapturingFlag(AUS_FlagPickup* Flag);
	void ScoreFlag();
	void HandleDeath();

	//UI Functions
	UFUNCTION(BlueprintPure, Category = "Player Stats")
	int32 GetLives() const { return Lives; }

	UFUNCTION(BlueprintPure, Category = "Player Stats")
	int32 GetScore() const;

	UFUNCTION(BlueprintPure, Category = "Flag")
	float GetCaptureTimeRemaining() const;

	// victory menu
	UFUNCTION()
	void OnReplication_Score();
	void OpenVictoryMenu();

	//defeat menu
	UFUNCTION()
	void OnReplication_Lives();
	void OpenDefeatMenu();

	//restart game for UI menus
	UFUNCTION(BlueprintCallable, Category = "Game")
	void RestartGame();

	UFUNCTION(Server, Reliable)
	void ServerRestartGame();

	//Replication
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	void Move(const struct FInputActionValue& Value);

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	FORCEINLINE USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE UCameraComponent* GetFollowCamera() const { return FollowCamera; }

private:
	float LastHitTime = 10.f;
};
