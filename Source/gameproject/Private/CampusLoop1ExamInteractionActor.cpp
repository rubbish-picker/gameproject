#include "CampusLoop1ExamInteractionActor.h"

#include "CampusInteractableComponent.h"
#include "CampusLoopStateSubsystem.h"
#include "CampusTimedSequenceComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"

ACampusLoop1ExamInteractionActor::ACampusLoop1ExamInteractionActor()
	: bAdvanceLoopOnComplete(true)
	, bKeepInteractiveAfterFailure(true)
	, IdleInteractionText(NSLOCTEXT("CampusHorror", "Loop1ExamIdle", "填写试卷"))
	, RunningInteractionText(NSLOCTEXT("CampusHorror", "Loop1ExamRunning", "继续答题"))
{
	PrimaryActorTick.bCanEverTick = false;
	SetActorHiddenInGame(true);

	InteractionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionBox"));
	SetRootComponent(InteractionBox);
	InteractionBox->SetBoxExtent(FVector(60.0f, 45.0f, 20.0f));
	InteractionBox->SetCollisionProfileName(TEXT("BlockAll"));

	Interactable = CreateDefaultSubobject<UCampusInteractableComponent>(TEXT("Interactable"));
	Interactable->InteractionText = IdleInteractionText;
	Interactable->bRestrictToLoopState = true;
	Interactable->RequiredLoopState = ECampusLoopState::Loop1_Normal;

	TimedSequence = CreateDefaultSubobject<UCampusTimedSequenceComponent>(TEXT("TimedSequence"));
	TimedSequence->RequiredStepCount = 8;
	TimedSequence->TimeLimitSeconds = 20.0f;
	TimedSequence->bResetProgressOnWrongStep = false;
}

void ACampusLoop1ExamInteractionActor::BeginPlay()
{
	Super::BeginPlay();

	Interactable->OnInteracted.AddDynamic(this, &ACampusLoop1ExamInteractionActor::HandleInteracted);
	TimedSequence->OnSequenceCompleted.AddDynamic(this, &ACampusLoop1ExamInteractionActor::HandleSequenceCompleted);
	TimedSequence->OnSequenceFailed.AddDynamic(this, &ACampusLoop1ExamInteractionActor::HandleSequenceFailed);
	UpdateInteractionText();
}

void ACampusLoop1ExamInteractionActor::HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* InteractedComponent)
{
	if (!TimedSequence->IsRunning())
	{
		TimedSequence->StartSequence();
	}
	else
	{
		TimedSequence->SubmitNextStep();
	}

	UpdateInteractionText();
}

void ACampusLoop1ExamInteractionActor::HandleSequenceCompleted()
{
	Interactable->bCanInteract = false;

	if (bAdvanceLoopOnComplete)
	{
		UGameInstance* GameInstance = GetGameInstance();
		if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr)
		{
			LoopSubsystem->AdvanceLoop();
		}
	}

	UpdateInteractionText();
}

void ACampusLoop1ExamInteractionActor::HandleSequenceFailed()
{
	Interactable->bCanInteract = bKeepInteractiveAfterFailure;
	TimedSequence->ResetSequence();
	UpdateInteractionText();
}

void ACampusLoop1ExamInteractionActor::UpdateInteractionText()
{
	Interactable->InteractionText = TimedSequence->IsRunning() ? RunningInteractionText : IdleInteractionText;
}
