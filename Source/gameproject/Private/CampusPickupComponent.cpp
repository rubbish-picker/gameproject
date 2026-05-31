#include "CampusPickupComponent.h"

#include "CampusInteractableComponent.h"
#include "CampusHorrorHUD.h"
#include "CampusInventoryComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace
{
const TCHAR* CampusPickupGetSoundPath = TEXT("/Game/Sound/get.get");
constexpr float CampusPickupGetSoundVolume = 9.0f;
}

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
	Owner->SetActorScale3D(NewScale);
	const FVector CurrentVisualCenter = ResolvePickupVisualCenter(Owner);
	Owner->AddActorWorldOffset(NewVisualCenter - CurrentVisualCenter, false, nullptr, ETeleportType::TeleportPhysics);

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
			PickupStartVisualCenter = ResolvePickupVisualCenter(Owner);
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

void UCampusPickupComponent::CancelPickup()
{
	bPickupInProgress = false;
	PickupElapsedSeconds = 0.0f;
	PendingPicker = nullptr;
	SetComponentTickEnabled(false);
	if (AActor* Owner = GetOwner())
	{
		Owner->SetActorEnableCollision(true);
	}
	RefreshInteractionText();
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
			if (USoundBase* GetSound = LoadObject<USoundBase>(nullptr, CampusPickupGetSoundPath))
			{
				UGameplayStatics::PlaySound2D(this, GetSound, CampusPickupGetSoundVolume);
			}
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
	else if (AActor* Owner = GetOwner())
	{
		Owner->SetActorEnableCollision(false);
	}
}

FVector UCampusPickupComponent::ResolvePickupTargetVisualCenter(AActor* Picker) const
{
	FVector PickerBodyCenter = PickupStartLocation;
	if (Picker)
	{
		if (const ACharacter* Character = Cast<ACharacter>(Picker))
		{
			if (const APawn* Pawn = Cast<APawn>(Character))
			{
				if (const AController* Controller = Pawn->GetController())
				{
					FRotator ViewRotation;
					Controller->GetPlayerViewPoint(PickerBodyCenter, ViewRotation);
				}
				else if (const UCameraComponent* CameraComponent = Character->FindComponentByClass<UCameraComponent>())
				{
					PickerBodyCenter = CameraComponent->GetComponentLocation();
				}
			}
			else if (const UCameraComponent* CameraComponent = Character->FindComponentByClass<UCameraComponent>())
			{
				PickerBodyCenter = CameraComponent->GetComponentLocation();
			}
			else if (const UCapsuleComponent* CapsuleComponent = Character->GetCapsuleComponent())
			{
				const float HalfHeight = CapsuleComponent->GetScaledCapsuleHalfHeight();
				PickerBodyCenter = CapsuleComponent->GetComponentLocation() + FVector(0.0f, 0.0f, HalfHeight * 0.62f);
			}
			else
			{
				PickerBodyCenter = Character->GetActorLocation();
			}
		}
		else
		{
			FVector BoundsOrigin = Picker->GetActorLocation();
			FVector BoundsExtent = FVector::ZeroVector;
			Picker->GetActorBounds(false, BoundsOrigin, BoundsExtent);
			PickerBodyCenter = BoundsOrigin + FVector(0.0f, 0.0f, BoundsExtent.Z * 0.35f);
		}
	}

	return PickerBodyCenter;
}

FVector UCampusPickupComponent::ResolvePickupVisualCenter(AActor* PickupOwner) const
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

	return BestPrimitive ? BestPrimitive->Bounds.Origin : PickupOwner->GetActorLocation();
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
