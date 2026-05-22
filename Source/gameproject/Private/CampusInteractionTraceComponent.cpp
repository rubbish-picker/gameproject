#include "CampusInteractionTraceComponent.h"

#include "Camera/CameraComponent.h"
#include "CampusInteractableComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

UCampusInteractionTraceComponent::UCampusInteractionTraceComponent()
	: TraceDistance(350.0f)
	, TraceChannel(ECC_Visibility)
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCampusInteractionTraceComponent::BeginPlay()
{
	Super::BeginPlay();
	UpdateFocusedInteractable();
}

void UCampusInteractionTraceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateFocusedInteractable();
}

FText UCampusInteractionTraceComponent::GetFocusedInteractionText() const
{
	return FocusedInteractable ? FocusedInteractable->InteractionText : FText::GetEmpty();
}

bool UCampusInteractionTraceComponent::TryInteract()
{
	return FocusedInteractable && FocusedInteractable->Interact(GetOwner());
}

void UCampusInteractionTraceComponent::UpdateFocusedInteractable()
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		SetFocusedInteractable(nullptr);
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	if (!GetTraceView(ViewLocation, ViewRotation))
	{
		SetFocusedInteractable(nullptr);
		return;
	}

	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * TraceDistance;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CampusInteractionTrace), false, Owner);
	FHitResult Hit;

	UCampusInteractableComponent* NewInteractable = nullptr;
	if (UWorld* World = GetWorld(); World && World->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, TraceChannel, QueryParams))
	{
		if (AActor* HitActor = Hit.GetActor())
		{
			NewInteractable = HitActor->FindComponentByClass<UCampusInteractableComponent>();
			if (NewInteractable && !NewInteractable->CanInteract(Owner))
			{
				NewInteractable = nullptr;
			}
		}
	}

	SetFocusedInteractable(NewInteractable);
}

void UCampusInteractionTraceComponent::SetFocusedInteractable(UCampusInteractableComponent* NewInteractable)
{
	if (FocusedInteractable == NewInteractable)
	{
		return;
	}

	UCampusInteractableComponent* OldInteractable = FocusedInteractable;
	FocusedInteractable = NewInteractable;
	OnFocusedInteractableChanged.Broadcast(OldInteractable, FocusedInteractable);
}

bool UCampusInteractionTraceComponent::GetTraceView(FVector& OutLocation, FRotator& OutRotation) const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return false;
	}

	if (const UCameraComponent* Camera = Owner->FindComponentByClass<UCameraComponent>())
	{
		OutLocation = Camera->GetComponentLocation();
		OutRotation = Camera->GetComponentRotation();
		return true;
	}

	const APawn* PawnOwner = Cast<APawn>(Owner);
	const AController* Controller = PawnOwner ? PawnOwner->GetController() : nullptr;
	if (Controller)
	{
		Controller->GetPlayerViewPoint(OutLocation, OutRotation);
		return true;
	}

	OutLocation = Owner->GetActorLocation();
	OutRotation = Owner->GetActorRotation();
	return true;
}
