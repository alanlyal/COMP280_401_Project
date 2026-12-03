// Fill out your copyright notice in the Description page of Project Settings.

//other
#include "Us_Player.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "US_FlagPickup.h"
#include "Net/UnrealNetwork.h"
#include "Blueprint/UserWidget.h"

//input
#include "Components/InputComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

//Restart game
#include "Kismet/GameplayStatics.h"

// Sets default values
AUs_Player::AUs_Player()
{
	//note this is the same script as the lab just modified for this project I added comments to new stuff and just some general notes :)
	bReplicates = true;

 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	// CameraBoom
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);// locks camare rotation
	CameraBoom->SetRelativeRotation(FRotator(-70.f, 0.f,0.f)); // makes it so the camera titls downward the number is flexible options are below
	//-90 is straigh up top down, -70 to about -60 is good for top down but any number above -60 (ex. -59) needs CameraBoom->SetUsingAbsoluteRotation(true); deleted
	CameraBoom->TargetArmLength = 1000.0f;// again this number is flexible if we want to zoom out more i just did 1000 compare to the lab version of 800
	CameraBoom->bDoCollisionTest = false; // prevents camera movement when hitting a wall 
	CameraBoom->bUsePawnControlRotation = false; 

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;


	GetCapsuleComponent()->InitCapsuleSize(60.f, 96.0f);
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -91.f));

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
}

// Called when the game starts or when spawned
void AUs_Player::BeginPlay()
{
	Super::BeginPlay();
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	if (IsLocallyControlled() && HUDWidgetClass)
	{
		UUserWidget* HUD = CreateWidget<UUserWidget>(GetWorld(), HUDWidgetClass);

		if (HUD)
		{
			HUD->AddToViewport();
		}
	}
}

// Called every frame
void AUs_Player::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AUs_Player::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AUs_Player::Move);
		
	}
}

void AUs_Player::Move(const FInputActionValue& Value)
{
	const auto MovementVector = Value.Get<FVector2D>();
	//GEngine->AddOnScreenDebugMessage(0, 5.f, FColor::Yellow, FString::Printf(TEXT("MovementVector: %s"), *MovementVector.ToString()));
	if (Controller != nullptr)
	{
		const auto Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);
		const auto ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const auto RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AUs_Player::SetCarriedFlag(AUS_FlagPickup* Flag)
{
	if (!HasAuthority()) return;

	CarriedFlag = Flag;
}


//SCORING & WINNING ================================================

void AUs_Player::OnReplication_Score()
{
	if (Score == 3)
	{
		OpenVictoryMenu();
	}
}

void AUs_Player::OpenVictoryMenu()
{
	if (IsLocallyControlled() && VictoryWidgetClass)
	{
		UUserWidget* VictoryWidget = CreateWidget<UUserWidget>(GetWorld(), VictoryWidgetClass);

		if (VictoryWidget)
		{
			VictoryWidget->AddToViewport();
		}
	}
}

void AUs_Player::ScoreFlag() // handles score
{
	if (!HasAuthority()) return;

	if (CarriedFlag == nullptr) return;

	Score++;

	UE_LOG(LogTemp, Warning, TEXT("Player Score: %d"), Score);

	CarriedFlag->ResetFlag();
	CarriedFlag = nullptr;

	//victory screen trigger

	if (Score == 3)
	{
		//listen server
		OpenVictoryMenu();

		GetCharacterMovement()->DisableMovement();
		SetActorEnableCollision(false);

	}


	ForceNetUpdate();
}

//DEATH, LIVES & DEFEAT ====================================================

void AUs_Player::OnReplication_Lives()
{
	if (Lives <= 0)
	{
		OpenDefeatMenu();
	}
}

void AUs_Player::OpenDefeatMenu()
{

	if (IsLocallyControlled() && DefeatWidgetClass)
	{
		UUserWidget* DefeatWidget = CreateWidget<UUserWidget>(GetWorld(), DefeatWidgetClass);

		if (DefeatWidget)
		{
			DefeatWidget->AddToViewport();
		}
	}

}

//When Player Dies
void AUs_Player::HandleDeath()
{
	if (!HasAuthority()) return;

	//Drops Flag
	if (CarriedFlag != nullptr)
	{
		CarriedFlag->ResetFlag();
		CarriedFlag = nullptr;
	}

	CapturingFlag = nullptr;
	Lives--;

	UE_LOG(LogTemp, Warning, TEXT("Remaining Lives: %d"), Lives);


	//Upon dying
	if (Lives <= 0)
	{
		Lives = 0;
		GetCharacterMovement()->DisableMovement();
		SetActorEnableCollision(false);

		//defeat menu
		OpenDefeatMenu();
	}

	ForceNetUpdate();
}

//RESTART GAME ========================================
void AUs_Player :: RestartGame() 
{
	
	ServerRestartGame(); //sends request from UI to server
		
}

void AUs_Player::ServerRestartGame()
{
	if (!HasAuthority()) return;

	//UGameplayStatics::OpenLevel(this, FName(*GetWorld()->GetName()));
	//^^^ finds name of map/level that character is in then uses "OpenLevel" to find/load that Level again 

	FString CurrentLevel = UGameplayStatics::GetCurrentLevelName(this, true); //finds map name that player is in, stores it in a string

	//restarts map for everyone in map
	GetWorld()->ServerTravel(CurrentLevel);
	// ^^ tells server to bring players to new map (which is current map) = restarts current map


}



void AUs_Player::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AUs_Player, CarriedFlag);
	DOREPLIFETIME(AUs_Player, Score);
	DOREPLIFETIME(AUs_Player, Lives);
	DOREPLIFETIME(AUs_Player, CapturingFlag);
}

void AUs_Player::SetCapturingFlag(AUS_FlagPickup* Flag)
{
	if (!HasAuthority()) return;

	CapturingFlag = Flag;

	ForceNetUpdate();
}

float AUs_Player::GetCaptureTimeRemaining() const
{
	if (CapturingFlag == nullptr) return 0.f;

	return CapturingFlag->GetCaptureTimeRemaining();
}