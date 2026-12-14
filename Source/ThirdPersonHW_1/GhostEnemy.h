#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GhostEnemy.generated.h"

UCLASS()
class THIRDPERSONHW_1_API AGhostEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	AGhostEnemy();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	// Текущее и максимальное здоровье призрака
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ghost")
	float Health;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ghost")
	float MaxHealth;

	// Урон в секунду, пока призрак находится в свете факела
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ghost")
	float TorchDamagePerSecond;

	// Длительность растворения перед уничтожением
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ghost")
	float DissolveDuration;

	// Дерево поведения сообщает, в свете призрак или нет
	UFUNCTION(BlueprintCallable, Category = "Ghost")
	void SetInTorchLight(bool bInLight);

	// Находится ли призрак в безопасной зоне у огня
	UFUNCTION(BlueprintCallable, Category = "Ghost")
	bool IsInSafeZone() const;

	// Реализуются в Blueprint, меняют параметры динамического материала
	UFUNCTION(BlueprintImplementableEvent, Category = "Ghost")
	void OnDamaged(float HealthRatio);

	UFUNCTION(BlueprintImplementableEvent, Category = "Ghost")
	void OnDissolveProgress(float DissolveAmount);

protected:
	// Вход и выход из безопасной зоны отслеживаем по пересечению с триггером костра
	UFUNCTION()
	void OnZoneBeginOverlap(AActor* OverlappedActor, AActor* OtherActor);
	UFUNCTION()
	void OnZoneEndOverlap(AActor* OverlappedActor, AActor* OtherActor);

	bool bInTorchLight;
	bool bDissolving;
	float DissolveElapsed;
	int32 SafeZoneCount;
};
