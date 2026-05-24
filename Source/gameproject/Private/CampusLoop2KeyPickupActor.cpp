#include "CampusLoop2KeyPickupActor.h"

#include "CampusInteractableComponent.h"
#include "CampusLoopStateSubsystem.h"
#include "CampusPickupComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ACampusLoop2KeyPickupActor::ACampusLoop2KeyPickupActor()
{
	PrimaryActorTick.bCanEverTick = false;

	KeyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KeyMesh"));
	SetRootComponent(KeyMesh);
	KeyMesh->SetCollisionProfileName(TEXT("BlockAll"));
	KeyMesh->SetRelativeScale3D(FVector(0.18f, 0.12f, 0.05f));
	KeyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 12.0f));

	Interactable = CreateDefaultSubobject<UCampusInteractableComponent>(TEXT("Interactable"));
	Interactable->InteractionText = NSLOCTEXT("CampusHorror", "KeyPickupInteractionText", "拾取钥匙");
	Interactable->bRestrictToLoopState = true;
	Interactable->RequiredLoopState = ECampusLoopState::Loop2_StealthChase;

	PickupComponent = CreateDefaultSubobject<UCampusPickupComponent>(TEXT("PickupComponent"));
	PickupComponent->ItemId = FName(TEXT("ClassroomKey"));
	PickupComponent->Count = 1;
	PickupComponent->InteractionText = NSLOCTEXT("CampusHorror", "KeyPickupInteractionTextAlt", "拾取钥匙");

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		KeyMesh->SetStaticMesh(CubeMesh.Object);
	}
}
