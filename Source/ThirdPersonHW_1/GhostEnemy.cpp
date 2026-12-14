#include "GhostEnemy.h"
#include "Engine/Engine.h"

AGhostEnemy::AGhostEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	MaxHealth = 100.f;
	Health = MaxHealth;
	TorchDamagePerSecond = 25.f;
	DissolveDuration = 1.5f;

	bInTorchLight = false;
	bDissolving = false;
	DissolveElapsed = 0.f;
	SafeZoneCount = 0;
}

void AGhostEnemy::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	SafeZoneCount = 0;

	OnActorBeginOverlap.AddDynamic(this, &AGhostEnemy::OnZoneBeginOverlap);
	OnActorEndOverlap.AddDynamic(this, &AGhostEnemy::OnZoneEndOverlap);
}

void AGhostEnemy::SetInTorchLight(bool bInLight)
{
	bInTorchLight = bInLight;
}

bool AGhostEnemy::IsInSafeZone() const
{
	return SafeZoneCount > 0;
}

void AGhostEnemy::OnZoneBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (OtherActor && OtherActor->ActorHasTag(FName("FireSource")))
	{
		SafeZoneCount++;
	}
}

void AGhostEnemy::OnZoneEndOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (OtherActor && OtherActor->ActorHasTag(FName("FireSource")) && SafeZoneCount > 0)
	{
		SafeZoneCount--;
	}
}

void AGhostEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Призрак растворяется, ведем прогресс и в конце уничтожаем актора
	if (bDissolving)
	{
		DissolveElapsed += DeltaTime;
		float Amount = DissolveElapsed / DissolveDuration;
		if (Amount >= 1.f)
		{
			OnDissolveProgress(1.f);
			Destroy();
			return;
		}
		OnDissolveProgress(Amount);
		return;
	}

	// Пока призрак в свете факела, он теряет здоровье
	if (bInTorchLight && Health > 0.f)
	{
		Health -= TorchDamagePerSecond * DeltaTime;
		if (Health < 0.f)
		{
			Health = 0.f;
		}

		OnDamaged(Health / MaxHealth);

		if (Health <= 0.f)
		{
			bDissolving = true;
			DissolveElapsed = 0.f;
		}
	}
}
