// Fill out your copyright notice in the Description page of Project Settings.


#include "US_FlagPickup.h"
#include "US_Player.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SceneComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "GameFramework/GameStateBase.h"

// Sets default values
AUS_FlagPickup::AUS_FlagPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;
	SetReplicateMovement(true);

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	FlagMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FlagMesh"));
	FlagMesh->SetupAttachment(RootComponent);
	FlagMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->SetupAttachment(RootComponent);

	Collision->SetSphereRadius(150.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);

}

// Called when the game starts or when spawned
void AUS_FlagPickup::BeginPlay()
{
	Super::BeginPlay();

	OriginalTransform = GetActorTransform();

	if (!HasAuthority()) return;

	OnActorBeginOverlap.AddDynamic(this, &AUS_FlagPickup::OnBeginOverlap);
	OnActorEndOverlap.AddDynamic(this, &AUS_FlagPickup::OnEndOverlap);
}

//When Player Overlaps with Flag
void AUS_FlagPickup::OnBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (!HasAuthority()) return;

	AUs_Player* Player = Cast<AUs_Player>(OtherActor);

	if (!Player || FlagCarrier != nullptr) return;
	if (OverlappingPlayer != nullptr) return;
	OverlappingPlayer = Player;

	OverlappingPlayer->SetCapturingFlag(this);

	if (AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		CaptureEndTime = GameState->GetServerWorldTimeSeconds() + PickupTime;
	}

	ForceNetUpdate();

	GetWorldTimerManager().SetTimer(PickupTimer, this, &AUS_FlagPickup::PickupFlag, PickupTime, false);
}

//When Player Leaves Flag Overlap
void AUS_FlagPickup::OnEndOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (!HasAuthority()) return;

	AUs_Player* Player = Cast<AUs_Player>(OtherActor);

	if (!IsValid(Player)) return;
	if (OverlappingPlayer != Player) return;

	OverlappingPlayer = nullptr;
	GetWorldTimerManager().ClearTimer(PickupTimer);

	Player->SetCapturingFlag(nullptr);
	CaptureEndTime = 0.f;

	ForceNetUpdate();
}

void AUS_FlagPickup::PickupFlag()
{
	if (!HasAuthority()) return;

	if (!IsValid(OverlappingPlayer)) return;

	AUs_Player* Player = OverlappingPlayer;
	GetWorldTimerManager().ClearTimer(PickupTimer);

	OverlappingPlayer = nullptr;
	Player->SetCapturingFlag(nullptr);
	CaptureEndTime = 0.f;

	FlagCarrier = Player;
	Player->SetCarriedFlag(this);

	AttachToComponent(FlagCarrier->GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	SetActorRelativeLocation(FVector(0.f, 0.f, 150.f));
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ForceNetUpdate();
}

void AUS_FlagPickup::OnRep_FlagCarrier()
{
	if (FlagCarrier != nullptr)
	{
		AttachToComponent(FlagCarrier->GetRootComponent(),
			FAttachmentTransformRules::SnapToTargetNotIncludingScale);

		SetActorRelativeLocation(FVector(0.f, 0.f, 150.f));

		Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	else
	{
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		
		SetActorTransform(OriginalTransform);

		Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
}

void AUS_FlagPickup::ResetFlag()
{
	if (!HasAuthority()) return;

	GetWorldTimerManager().ClearTimer(PickupTimer);
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorTransform(OriginalTransform);

	if (FlagCarrier != nullptr)
	{
		FlagCarrier->SetCarriedFlag(nullptr);
	}

	FlagCarrier = nullptr;
	OverlappingPlayer = nullptr;

	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	ForceNetUpdate();
}

void AUS_FlagPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AUS_FlagPickup, FlagCarrier);
	DOREPLIFETIME(AUS_FlagPickup, CaptureEndTime);
}

float AUS_FlagPickup::GetCaptureTimeRemaining() const
{
	if (CaptureEndTime <= 0.f) return 0.f;

	if (AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		return FMath::Max(0.f, CaptureEndTime - GameState->GetServerWorldTimeSeconds());
	}

	return 0.f;
}