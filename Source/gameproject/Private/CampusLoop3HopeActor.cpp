#include "CampusLoop3HopeActor.h"

#include "CampusHorrorHUD.h"
#include "CampusInteractableComponent.h"
#include "CampusLoopStateSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ACampusLoop3HopeActor::ACampusLoop3HopeActor()
	: EndingNarration(NSLOCTEXT("CampusHorror", "Loop3HopeEnding", "天亮了。你终于醒来。"))
	, ReturnDelaySeconds(3.0f)
	, ReturnLevelName(TEXT("/Game/inclassroom"))
{
	PrimaryActorTick.bCanEverTick = false;

	HopeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HopeMesh"));
	SetRootComponent(HopeMesh);
	HopeMesh->SetCollisionProfileName(TEXT("BlockAll"));
	HopeMesh->SetRelativeScale3D(FVector(0.35f, 0.04f, 0.25f));

	Interactable = CreateDefaultSubobject<UCampusInteractableComponent>(TEXT("Interactable"));
	Interactable->InteractionText = NSLOCTEXT("CampusHorror", "Loop3HopeInteraction", "拾起照片");
	Interactable->bRestrictToLoopState = true;
	Interactable->RequiredLoopState = ECampusLoopState::Loop3_DreamBreak;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		HopeMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ACampusLoop3HopeActor::BeginPlay()
{
	Super::BeginPlay();

	if (Interactable)
	{
		Interactable->OnInteracted.AddDynamic(this, &ACampusLoop3HopeActor::HandleInteracted);
	}

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance->GetSubsystem<UCampusLoopStateSubsystem>())
		{
			LoopSubsystem->OnLoopStateChanged.RemoveDynamic(this, &ACampusLoop3HopeActor::HandleLoopStateChanged);
			LoopSubsystem->OnLoopStateChanged.AddDynamic(this, &ACampusLoop3HopeActor::HandleLoopStateChanged);
		}
	}

	RefreshLoopVisibility();
}

void ACampusLoop3HopeActor::HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* InteractedComponent)
{
	(void)InteractingActor;
	(void)InteractedComponent;

	if (Interactable)
	{
		Interactable->bCanInteract = false;
	}

	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (ACampusHorrorHUD* CampusHUD = PlayerController->GetHUD<ACampusHorrorHUD>())
		{
			CampusHUD->ShowNarration(EndingNarration, ReturnDelaySeconds, FLinearColor(1.0f, 0.86f, 0.18f, 1.0f));
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(ReturnTimerHandle, this, &ACampusLoop3HopeActor::FinishEnding, ReturnDelaySeconds, false);
	}
}

void ACampusLoop3HopeActor::HandleLoopStateChanged(ECampusLoopState OldState, ECampusLoopState NewState)
{
	(void)OldState;
	(void)NewState;
	RefreshLoopVisibility();
}

void ACampusLoop3HopeActor::RefreshLoopVisibility()
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	const bool bInLoop3 = LoopSubsystem && LoopSubsystem->IsInLoopState(ECampusLoopState::Loop3_DreamBreak);

	SetActorHiddenInGame(!bInLoop3);
	SetActorEnableCollision(bInLoop3);
	if (Interactable)
	{
		Interactable->bCanInteract = bInLoop3;
	}
}

void ACampusLoop3HopeActor::FinishEnding()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance->GetSubsystem<UCampusLoopStateSubsystem>())
		{
			LoopSubsystem->ResetToFirstLoop();
		}
	}

	if (!ReturnLevelName.IsNone())
	{
		UGameplayStatics::OpenLevel(this, ReturnLevelName);
	}
}
