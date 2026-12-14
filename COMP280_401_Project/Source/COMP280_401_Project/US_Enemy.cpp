// Fill out your copyright notice in the Description page of Project Settings.


#include "US_Enemy.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "ToolBuilderUtil.h"
#include "Us_Player.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Perception/PawnSensingComponent.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"

// Sets default values
AUS_Enemy::AUS_Enemy()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();
	
	PawnSense = CreateDefaultSubobject<UPawnSensingComponent>(TEXT("PawnSense"));
	PawnSense->SensingInterval = .8f;
	PawnSense->SetPeripheralVisionAngle(45.f);
	PawnSense->SightRadius = 1500.f;
	PawnSense->HearingThreshold = 400.f;
	PawnSense->LOSHearingThreshold = 800.f;
	
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->SetSphereRadius(70);
	Collision->SetupAttachment(RootComponent);
	GetCapsuleComponent()->InitCapsuleSize(60.f, 96.0f);
	GetCapsuleComponent()->SetGenerateOverlapEvents(true);
	
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = 200.0f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	
	LastTimeSeen = 0.f;
	LOSBreakTime = 3.f;
}

// Called when the game starts or when spawned
void AUS_Enemy::BeginPlay()
{
	Super::BeginPlay();
	
	SetNextPatrolLocation();
}

// Called every frame
void AUS_Enemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GetLocalRole() != ROLE_Authority) return;
	if (GetCharacterMovement()->MaxWalkSpeed == ChaseSpeed)
	{
		if (GetVelocity().SizeSquared2D() < 1.f)
		{
			GetController()->StopMovement();
			SetNextPatrolLocation();
		}
		
		if (GetPawnSense()->HasLineOfSightTo(PlayerPawn))
		{
			LastTimeSeen = GetWorld()->GetTimeSeconds();
		}
		
		if (!GetPawnSense()->HasLineOfSightTo(PlayerPawn))
		{
			float TimeSinceSeen = GetWorld()->GetTimeSeconds() - LastTimeSeen;
			
			if (TimeSinceSeen > LOSBreakTime)
			{
				GetController()->StopMovement();
				SetNextPatrolLocation();
				PlayerPawn = nullptr;
			}

		}
		
		return;
	}
	
	if (FVector::Dist(GetActorLocation(), PatrolLocation) < 500.f)
	{
		SetNextPatrolLocation();
	}
}

// Called to bind functionality to input
void AUS_Enemy::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

void AUS_Enemy::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (GetLocalRole() != ROLE_Authority) return;
	OnActorBeginOverlap.AddDynamic(this, &AUS_Enemy::OnBeginOverlap);
	GetPawnSense()->OnSeePawn.AddDynamic(this, &AUS_Enemy::OnPawnDetected);
}

void AUS_Enemy::OnPawnDetected(APawn* Pawn)
{
	if (!Pawn->IsA<AUs_Player>()) return;
	if (GetCharacterMovement()->MaxWalkSpeed != ChaseSpeed)
	{
		Chase(Pawn);
		PlayerPawn = Pawn;
	}
}

void AUS_Enemy::OnBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (!HasAuthority()) return;

	AUs_Player* Player = Cast<AUs_Player>(OtherActor);
	if (!Player) return;

	Player->HandleDeath();
	if (Player->GetLives() > 0)
	{
		APlayerStart* PlayerStart = Cast<APlayerStart>(UGameplayStatics::GetActorOfClass(GetWorld(), APlayerStart::StaticClass()));

		if (PlayerStart)
		{
			Player->TeleportTo(PlayerStart->GetActorLocation(), PlayerStart->GetActorRotation());
		}
	}

	SetNextPatrolLocation();
}

void AUS_Enemy::SetNextPatrolLocation()
{
	if (GetLocalRole() != ROLE_Authority) return;
	GetCharacterMovement()->MaxWalkSpeed = PatrolSpeed;
	const auto LocationFound = UNavigationSystemV1::K2_GetRandomReachablePointInRadius(this,
		GetActorLocation(), PatrolLocation, PatrolRadius);
	if (LocationFound)
	{
		UAIBlueprintHelperLibrary::SimpleMoveToLocation(GetController(), PatrolLocation);
	}
}

void AUS_Enemy::Chase(APawn* Pawn)
{
	if (GetLocalRole() != ROLE_Authority) return;
	LastTimeSeen = GetWorld()->GetTimeSeconds();
	GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;
	UAIBlueprintHelperLibrary::SimpleMoveToActor(GetController(), Pawn);
}
