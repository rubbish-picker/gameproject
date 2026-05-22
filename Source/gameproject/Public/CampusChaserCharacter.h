#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CampusChaserCharacter.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCampusChaserCaughtSignature, AActor*, CaughtActor);

UCLASS()
class GAMEPROJECT_API ACampusChaserCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ACampusChaserCharacter();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Chase")
	float ChaseSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Chase")
	float RepathInterval;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Chase")
	float AcceptanceRadius;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Chase")
	bool bAutoStartChase;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Chase")
	bool bOnlyCatchPlayerPawn;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Chase")
	FCampusChaserCaughtSignature OnCaughtActor;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Chase")
	void StartChase(AActor* NewTarget);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Chase")
	void StartChasingPlayer();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Chase")
	void StopChase();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Chase")
	AActor* GetChaseTarget() const { return ChaseTarget; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void UpdateChasePath();

	FTimerHandle RepathTimerHandle;

	UPROPERTY()
	TObjectPtr<AActor> ChaseTarget;
};
