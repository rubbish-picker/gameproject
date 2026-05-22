#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CampusTimedSequenceComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCampusSequenceProgressSignature, int32, CurrentStep, int32, RequiredSteps);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCampusSequenceSimpleSignature);

UCLASS(ClassGroup = (CampusHorror), meta = (BlueprintSpawnableComponent))
class GAMEPROJECT_API UCampusTimedSequenceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCampusTimedSequenceComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Sequence", meta = (ClampMin = "1"))
	int32 RequiredStepCount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Sequence", meta = (ClampMin = "0.1"))
	float TimeLimitSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Sequence")
	bool bResetProgressOnWrongStep;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Sequence")
	FCampusSequenceSimpleSignature OnSequenceStarted;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Sequence")
	FCampusSequenceProgressSignature OnSequenceProgress;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Sequence")
	FCampusSequenceSimpleSignature OnSequenceCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Sequence")
	FCampusSequenceSimpleSignature OnSequenceFailed;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Sequence")
	void StartSequence();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Sequence")
	void CancelSequence();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Sequence")
	void ResetSequence();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Sequence")
	bool SubmitStep(int32 StepIndex);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Sequence")
	bool SubmitNextStep();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Sequence")
	bool IsRunning() const { return bIsRunning; }

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Sequence")
	int32 GetCurrentStepIndex() const { return CurrentStepIndex; }

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Sequence")
	float GetRemainingTime() const;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void CompleteSequence();
	void FailSequence();

	FTimerHandle SequenceTimerHandle;

	UPROPERTY()
	bool bIsRunning;

	UPROPERTY()
	int32 CurrentStepIndex;
};
