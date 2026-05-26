#include "CampusPickupComponent.h"

#include "CampusInteractableComponent.h"
#include "CampusHorrorHUD.h"
#include "CampusInventoryComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

UCampusPickupComponent::UCampusPickupComponent()
	: InteractionText(NSLOCTEXT("CampusHorror", "PickupInteractionText", "拾取"))
	, ItemId(NAME_None)
	, Count(1)
	, bDestroyOwnerAfterPickup(true)
	, bAutoBindInteractable(true)
	, bAnimatePickupToPicker(true)
	, PickupFlyDuration(0.38f)
	, PickupFlyArcHeight(0.0f)
	, PickupElapsedSeconds(0.0f)
	, bPickupInProgress(false)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UCampusPickupComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoBindInteractable)
	{
		BindInteractable(GetOwner()->FindComponentByClass<UCampusInteractableComponent>());
	}
}

void UCampusPickupComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	if (!Owner || !bPickupInProgress)
	{
		SetComponentTickEnabled(false);
		return;
	}

	PickupElapsedSeconds += DeltaTime;
	const float Alpha = FMath::Clamp(PickupElapsedSeconds / FMath::Max(PickupFlyDuration, 0.05f), 0.0f, 1.0f);
	const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.2f);
	FVector NewVisualCenter = FMath::Lerp(PickupStartVisualCenter, PickupTargetVisualCenter, SmoothAlpha);
	if (!FMath::IsNearlyZero(PickupFlyArcHeight))
	{
		NewVisualCenter.Z += FMath::Sin(SmoothAlpha * PI) * PickupFlyArcHeight;
	}
	const FVector NewScale = FMath::Lerp(PickupStartScale, PickupStartScale * 0.12f, SmoothAlpha);
	const FVector ScaleRatio(
		FMath::IsNearlyZero(PickupStartScale.X) ? 1.0f : NewScale.X / PickupStartScale.X,
		FMath::IsNearlyZero(PickupStartScale.Y) ? 1.0f : NewScale.Y / PickupStartScale.Y,
		FMath::IsNearlyZero(PickupStartScale.Z) ? 1.0f : NewScale.Z / PickupStartScale.Z);
	const FVector NewLocation = NewVisualCenter - PickupVisualCenterOffset * ScaleRatio;
	Owner->SetActorLocation(NewLocation, false, nullptr, ETeleportType::TeleportPhysics);
	Owner->SetActorScale3D(NewScale);

	if (Alpha >= 1.0f)
	{
		CompletePickup();
	}
}

void UCampusPickupComponent::BindInteractable(UCampusInteractableComponent* Interactable)
{
	if (BoundInteractable)
	{
		BoundInteractable->OnInteracted.RemoveDynamic(this, &UCampusPickupComponent::HandleInteracted);
	}

	BoundInteractable = Interactable;
	if (BoundInteractable)
	{
		BoundInteractable->OnInteracted.AddDynamic(this, &UCampusPickupComponent::HandleInteracted);
		RefreshInteractionText();
	}
}

bool UCampusPickupComponent::Pickup(AActor* Picker)
{
	if (!Picker || ItemId.IsNone() || Count <= 0 || bPickupInProgress)
	{
		return false;
	}

	UCampusInventoryComponent* Inventory = Picker->FindComponentByClass<UCampusInventoryComponent>();
	if (!Inventory)
	{
		return false;
	}

	if (BoundInteractable)
	{
		BoundInteractable->bCanInteract = false;
		BoundInteractable->InteractionText = FText::GetEmpty();
	}

	if (bAnimatePickupToPicker)
	{
		if (AActor* Owner = GetOwner())
		{
			MakeOwnerMovable();
			PendingPicker = Picker;
			PickupStartLocation = Owner->GetActorLocation();
			PickupStartScale = Owner->GetActorScale3D();
			PickupVisualCenterOffset = ResolvePickupVisualCenterOffset(Owner);
			PickupStartVisualCenter = PickupStartLocation + PickupVisualCenterOffset;
			PickupTargetVisualCenter = ResolvePickupTargetVisualCenter(Picker);
			PickupElapsedSeconds = 0.0f;
			bPickupInProgress = true;
			Owner->SetActorEnableCollision(false);
			SetComponentTickEnabled(true);
			return true;
		}
	}

	PendingPicker = Picker;
	CompletePickup();
	return true;
}

void UCampusPickupComponent::HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable)
{
	Pickup(InteractingActor);
}

void UCampusPickupComponent::RefreshInteractionText()
{
	if (BoundInteractable)
	{
		BoundInteractable->InteractionText = InteractionText;
		BoundInteractable->bCanInteract = true;
	}
}

void UCampusPickupComponent::CompletePickup()
{
	AActor* Picker = PendingPicker.Get();
	if (Picker)
	{
		if (const APawn* Pawn = Cast<APawn>(Picker))
		{
			if (const APlayerController* PlayerController = Cast<APlayerController>(Pawn->GetController()))
			{
				if (ACampusHorrorHUD* CampusHUD = Cast<ACampusHorrorHUD>(PlayerController->GetHUD()))
				{
					CampusHUD->CacheInventoryIconFromActor(ItemId, GetOwner());
				}
			}
		}

		if (UCampusInventoryComponent* Inventory = Picker->FindComponentByClass<UCampusInventoryComponent>())
		{
			Inventory->AddItem(ItemId, Count);
			OnPickedUp.Broadcast(Picker, ItemId);
		}
	}

	bPickupInProgress = false;
	SetComponentTickEnabled(false);

	if (bDestroyOwnerAfterPickup)
	{
		if (AActor* Owner = GetOwner())
		{
			Owner->Destroy();
		}
	}
}

FVector UCampusPickupComponent::ResolvePickupTargetVisualCenter(AActor* Picker) const
{
	FVector PickerBodyCenter = PickupStartLocation;
	if (Picker)
	{
		if (const ACharacter* Character = Cast<ACharacter>(Picker))
		{
			if (const UCapsuleComponent* CapsuleComponent = Character->GetCapsuleComponent())
			{
				PickerBodyCenter = CapsuleComponent->GetComponentLocation();
			}
			else
			{
				PickerBodyCenter = Character->GetActorLocation();
			}
		}
		else
		{
			PickerBodyCenter = Picker->GetActorLocation();
		}
	}

	return PickerBodyCenter;
}

FVector UCampusPickupComponent::ResolvePickupVisualCenterOffset(AActor* PickupOwner) const
{
	if (!PickupOwner)
	{
		return FVector::ZeroVector;
	}

	const UPrimitiveComponent* BestPrimitive = nullptr;
	float BestRadius = 0.0f;
	TArray<UPrimitiveComponent*> PrimitiveComponents;
	PickupOwner->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
	for (const UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (!PrimitiveComponent || !PrimitiveComponent->IsVisible())
		{
			continue;
		}

		const float Radius = PrimitiveComponent->Bounds.SphereRadius;
		if (Radius > BestRadius)
		{
			BestRadius = Radius;
			BestPrimitive = PrimitiveComponent;
		}
	}

	return BestPrimitive ? BestPrimitive->Bounds.Origin - PickupOwner->GetActorLocation() : FVector::ZeroVector;
}

void UCampusPickupComponent::MakeOwnerMovable() const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	TArray<USceneComponent*> SceneComponents;
	Owner->GetComponents<USceneComponent>(SceneComponents);
	for (USceneComponent* SceneComponent : SceneComponents)
	{
		if (SceneComponent)
		{
			SceneComponent->SetMobility(EComponentMobility::Movable);
		}
	}

	TArray<UPrimitiveComponent*> PrimitiveComponents;
	Owner->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
	for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (PrimitiveComponent)
		{
			PrimitiveComponent->SetSimulatePhysics(false);
			PrimitiveComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}
