#include "CampusExamDeskActor.h"

#include "CampusInteractableComponent.h"
#include "CampusLoopStateSubsystem.h"
#include "CampusTimedSequenceComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "UObject/ConstructorHelpers.h"

ACampusExamDeskActor::ACampusExamDeskActor()
	: bAdvanceLoopOnComplete(true)
	, bResetSequenceOnFail(true)
	, IdleInteractionText(NSLOCTEXT("CampusHorror", "ExamDeskIdle", "Start exam"))
	, RunningInteractionText(NSLOCTEXT("CampusHorror", "ExamDeskRunning", "Answer next"))
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	InteractionBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionBounds"));
	InteractionBounds->SetupAttachment(SceneRoot);
	InteractionBounds->SetBoxExtent(FVector(70.0f, 55.0f, 55.0f));
	InteractionBounds->SetRelativeLocation(FVector(0.0f, 0.0f, 55.0f));
	InteractionBounds->SetCollisionProfileName(TEXT("BlockAll"));

	DeskMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DeskMesh"));
	DeskMesh->SetupAttachment(SceneRoot);
	DeskMesh->SetRelativeScale3D(FVector(1.4f, 1.0f, 0.45f));
	DeskMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 45.0f));
	DeskMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PaperMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PaperMesh"));
	PaperMesh->SetupAttachment(SceneRoot);
	PaperMesh->SetRelativeScale3D(FVector(0.55f, 0.38f, 0.02f));
	PaperMesh->SetRelativeLocation(FVector(8.0f, 0.0f, 92.0f));
	PaperMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		DeskMesh->SetStaticMesh(CubeMesh.Object);
		PaperMesh->SetStaticMesh(CubeMesh.Object);
	}

	Interactable = CreateDefaultSubobject<UCampusInteractableComponent>(TEXT("Interactable"));
	Interactable->InteractionText = IdleInteractionText;
	Interactable->bRestrictToLoopState = true;
	Interactable->RequiredLoopState = ECampusLoopState::Loop1_Normal;

	TimedSequence = CreateDefaultSubobject<UCampusTimedSequenceComponent>(TEXT("TimedSequence"));
	TimedSequence->RequiredStepCount = 8;
	TimedSequence->TimeLimitSeconds = 20.0f;
	TimedSequence->bResetProgressOnWrongStep = false;
}

void ACampusExamDeskActor::BeginPlay()
{
	Super::BeginPlay();

	Interactable->OnInteracted.AddDynamic(this, &ACampusExamDeskActor::HandleInteracted);
	TimedSequence->OnSequenceCompleted.AddDynamic(this, &ACampusExamDeskActor::HandleSequenceCompleted);
	TimedSequence->OnSequenceFailed.AddDynamic(this, &ACampusExamDeskActor::HandleSequenceFailed);
	UpdateInteractionText();
}

void ACampusExamDeskActor::HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* InteractedComponent)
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

void ACampusExamDeskActor::HandleSequenceCompleted()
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

void ACampusExamDeskActor::HandleSequenceFailed()
{
	if (bResetSequenceOnFail)
	{
		TimedSequence->ResetSequence();
	}

	UpdateInteractionText();
}

void ACampusExamDeskActor::UpdateInteractionText()
{
	Interactable->InteractionText = TimedSequence->IsRunning() ? RunningInteractionText : IdleInteractionText;
}
