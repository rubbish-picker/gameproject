#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusLoop1ExamInteractionActor.generated.h"

class UBoxComponent;
class UCampusInteractableComponent;
class UCampusTimedSequenceComponent;

UCLASS()
class GAMEPROJECT_API ACampusLoop1ExamInteractionActor : public AActor
{
	GENERATED_BODY()

public:
	ACampusLoop1ExamInteractionActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Loop1")
	TObjectPtr<UBoxComponent> InteractionBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Loop1")
	TObjectPtr<UCampusInteractableComponent> Interactable;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Loop1")
	TObjectPtr<UCampusTimedSequenceComponent> TimedSequence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1")
	bool bAdvanceLoopOnComplete;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1")
	bool bKeepInteractiveAfterFailure;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1")
	FText IdleInteractionText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1")
	FText RunningInteractionText;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* InteractedComponent);

	UFUNCTION()
	void HandleSequenceCompleted();

	UFUNCTION()
	void HandleSequenceFailed();

	void UpdateInteractionText();
};
