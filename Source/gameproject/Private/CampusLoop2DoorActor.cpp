#include "CampusLoop2DoorActor.h"

#include "CampusDoorComponent.h"
#include "CampusInteractableComponent.h"
#include "CampusLoopStateSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ACampusLoop2DoorActor::ACampusLoop2DoorActor()
	: HallwayLevelName(TEXT("/Game/zoulang"))
{
	PrimaryActorTick.bCanEverTick = true;

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	SetRootComponent(DoorMesh);
	DoorMesh->SetCollisionProfileName(TEXT("BlockAll"));
	DoorMesh->SetRelativeScale3D(FVector(0.65f, 0.14f, 2.1f));
	DoorMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 100.0f));

	Interactable = CreateDefaultSubobject<UCampusInteractableComponent>(TEXT("Interactable"));
	Interactable->InteractionText = NSLOCTEXT("CampusHorror", "DoorInteractionText", "开门");
	Interactable->bRestrictToLoopState = true;
	Interactable->RequiredLoopState = ECampusLoopState::Loop2_StealthChase;

	DoorComponent = CreateDefaultSubobject<UCampusDoorComponent>(TEXT("DoorComponent"));
	DoorComponent->RequiredItemId = FName(TEXT("ClassroomKey"));
	DoorComponent->bConsumeRequiredItem = false;
	DoorComponent->InteractionText = NSLOCTEXT("CampusHorror", "DoorInteractionTextAlt", "开门");
	DoorComponent->LockedInteractionText = NSLOCTEXT("CampusHorror", "DoorLockedInteractionTextAlt", "需要钥匙");

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		DoorMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ACampusLoop2DoorActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UGameInstance* GameInstance = GetGameInstance();
	const UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	const bool bLoop2Active = LoopSubsystem && LoopSubsystem->IsInLoopState(ECampusLoopState::Loop2_StealthChase);
	SetActorHiddenInGame(!bLoop2Active);
	SetActorEnableCollision(bLoop2Active);
}

void ACampusLoop2DoorActor::BeginPlay()
{
	Super::BeginPlay();

	if (DoorComponent)
	{
		DoorComponent->OnDoorOpened.AddDynamic(this, &ACampusLoop2DoorActor::HandleDoorOpened);
	}
}

void ACampusLoop2DoorActor::HandleDoorOpened(AActor* InteractingActor)
{
	(void)InteractingActor;

	if (!HallwayLevelName.IsNone())
	{
		UGameplayStatics::OpenLevel(this, HallwayLevelName);
	}
}
