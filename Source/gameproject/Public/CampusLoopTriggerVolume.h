#pragma once

#include "CoreMinimal.h"
#include "CampusLoopStateSubsystem.h"
#include "Engine/TriggerBox.h"
#include "CampusLoopTriggerVolume.generated.h"

UENUM(BlueprintType)
enum class ECampusLoopTriggerMode : uint8
{
	AdvanceLoop UMETA(DisplayName = "Advance Loop"),
	ResetToLoop1 UMETA(DisplayName = "Reset To Loop 1"),
	SetSpecificLoop UMETA(DisplayName = "Set Specific Loop")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCampusLoopTriggerSignature, AActor*, TriggeringActor, ECampusLoopState, NewLoopState);

UCLASS()
class GAMEPROJECT_API ACampusLoopTriggerVolume : public ATriggerBox
{
	GENERATED_BODY()

public:
	ACampusLoopTriggerVolume();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop")
	ECampusLoopTriggerMode TriggerMode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop", meta = (EditCondition = "TriggerMode == ECampusLoopTriggerMode::SetSpecificLoop"))
	ECampusLoopState SpecificLoopState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop")
	bool bOnlyPlayerPawn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop")
	bool bTriggerOnce;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Loop")
	FCampusLoopTriggerSignature OnLoopTriggered;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBeginOverlap(AActor* OverlappedActor, AActor* OtherActor);

	UPROPERTY()
	bool bHasTriggered;
};
