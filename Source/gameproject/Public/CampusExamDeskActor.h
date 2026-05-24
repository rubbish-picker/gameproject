#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusExamDeskActor.generated.h"

class UBoxComponent;
class UCampusInteractableComponent;
class UCampusTimedSequenceComponent;
class UStaticMeshComponent;

UCLASS()
class GAMEPROJECT_API ACampusExamDeskActor : public AActor
{
	GENERATED_BODY()

public:
	ACampusExamDeskActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Exam")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Exam")
	TObjectPtr<UBoxComponent> InteractionBounds;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Exam")
	TObjectPtr<UStaticMeshComponent> DeskMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Exam")
	TObjectPtr<UStaticMeshComponent> PaperMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Exam")
	TObjectPtr<UCampusInteractableComponent> Interactable;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campus Horror|Exam")
	TObjectPtr<UCampusTimedSequenceComponent> TimedSequence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Exam")
	bool bAdvanceLoopOnComplete;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Exam")
	bool bResetSequenceOnFail;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Exam")
	FText IdleInteractionText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Exam")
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
