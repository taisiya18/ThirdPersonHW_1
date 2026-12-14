#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "MyCharacter.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInteract);

UCLASS()
class THIRDPERSONHW_1_API AMyCharacter : public ACharacter
{
	GENERATED_BODY()
public:
	AMyCharacter();
protected:
	virtual void BeginPlay() override;
public:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* MoveAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* LookAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* SprintAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* InteractAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* JumpAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	class UInputAction* TorchAction;

	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnInteract OnInteract;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bIsSprinting;

	UPROPERTY(BlueprintReadOnly, Category = "Stamina")
	float Stamina;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float MaxStamina;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float StaminaDrainRate;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float StaminaRegenRate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torch")
	class UStaticMeshComponent* TorchMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torch")
	class UPointLightComponent* TorchLight;
	UPROPERTY(BlueprintReadOnly, Category = "Torch")
	bool bIsTorchOn;

	UPROPERTY(BlueprintReadOnly, Category = "Torch")
	float TorchFuel;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Torch")
	float MaxTorchFuel;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Torch")
	float TorchFuelDrainRate;

	// Пополнение запаса факела, вызывается источником огня через делегат
	UFUNCTION(BlueprintCallable, Category = "Torch")
	void RefillTorch(float Amount);

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartSprint(const FInputActionValue& Value);
	void StopSprint(const FInputActionValue& Value);
	void Interact(const FInputActionValue& Value);
	void ToggleTorch();
	float DefaultWalkSpeed;
	float SprintSpeed;
	float TorchBaseIntensity;
	float TorchBaseRadius;
};
