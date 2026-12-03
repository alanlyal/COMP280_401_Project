// Fill out your copyright notice in the Description page of Project Settings.


#include "US_PlayerBase.h"
#include "Us_Player.h"
#include "Components/SphereComponent.h"

// Sets default values
AUS_PlayerBase::AUS_PlayerBase()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	SetRootComponent(Collision);

	Collision->SetSphereRadius(250.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision-> SetGenerateOverlapEvents(true);

}

// Called when the game starts or when spawned
void AUS_PlayerBase::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		OnActorBeginOverlap.AddDynamic(this, &AUS_PlayerBase::OnBeginOverlap);
	}
}

void AUS_PlayerBase::OnBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (!HasAuthority()) return;

	AUs_Player* Player = Cast<AUs_Player>(OtherActor);

	if (!Player) return;
	Player->ScoreFlag();
}