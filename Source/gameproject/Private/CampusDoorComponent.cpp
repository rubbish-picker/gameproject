#include "CampusDoorComponent.h"

#include "CampusInteractableComponent.h"
#include "CampusInventoryComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

namespace
{
const TCHAR* CampusDoorOpenSoundPath = TEXT("/Game/Sound/door.door");
constexpr float CampusDoorOpenSoundVolume = 1.35f;
}

UCampusDoorComponent::UCampusDoorComponent()
	: InteractionText(NSLOCTEXT("CampusHorror", "DoorInteractionText", "开门"))
	, LockedInteractionText(NSLOCTEXT("CampusHorror", "DoorLockedInteractionText", "需要钥匙"))
	, RequiredItemId(NAME_None)
	, bConsumeRequiredItem(false)
	, bAutoBindInteractable(true)
	, bDisableCollisionOnOpen(true)
	, bAnimateOwnerOnOpen(false)
	, OpenYawDegrees(92.0f)
	, bUseMeshBoundsAsOpenPivot(true)
	, BoundsOpenPivotSide(-1.0f)
	, OpenPivotLocalOffset(FVector::ZeroVector)
	, OpenTravelDelaySeconds(0.75f)
	, TravelLevelName(NAME_None)
	, OpenSoundOverride(nullptr)
	, OpenSoundVolume(CampusDoorOpenSoundVolume)
	, bIsOpen(false)
	, ClosedOwnerLocation(FVector::ZeroVector)
	, CachedOpenPivotLocalOffset(FVector::ZeroVector)
	, OpenElapsedSeconds(0.0f)
	, bOpeningOwner(false)
	, bTravelQueued(false)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UCampusDoorComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoBindInteractable)
	{
		BindInteractable(GetOwner()->FindComponentByClass<UCampusInteractableComponent>());
	}

	if (const AActor* Owner = GetOwner())
	{
		ClosedOwnerLocation = Owner->GetActorLocation();
		ClosedOwnerRotation = Owner->GetActorRotation();
	}
}

void UCampusDoorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	if (!Owner || !bOpeningOwner)
	{
		SetComponentTickEnabled(false);
		return;
	}

	MakeOwnerMovable();
	OpenElapsedSeconds += DeltaTime;
	const float Alpha = FMath::Clamp(OpenElapsedSeconds / FMath::Max(OpenTravelDelaySeconds, 0.05f), 0.0f, 1.0f);
	const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);
	const FRotator NewRotation = ClosedOwnerRotation + FRotator(0.0f, OpenYawDegrees * SmoothAlpha, 0.0f);
	const FVector PivotWorld = ClosedOwnerLocation + ClosedOwnerRotation.RotateVector(CachedOpenPivotLocalOffset);
	const FVector NewLocation = PivotWorld - NewRotation.RotateVector(CachedOpenPivotLocalOffset);
	Owner->SetActorLocationAndRotation(NewLocation, NewRotation, false, nullptr, ETeleportType::TeleportPhysics);

	if (Alpha >= 1.0f)
	{
		bOpeningOwner = false;
		SetComponentTickEnabled(false);
	}
}

bool UCampusDoorComponent::TryOpen(AActor* InteractingActor)
{
	if (bIsOpen)
	{
		return true;
	}

	if (!HasRequiredItem(InteractingActor))
	{
		RefreshInteractionText(InteractingActor);
		OnDoorLocked.Broadcast(InteractingActor);
		return false;
	}

	if (bConsumeRequiredItem && !RequiredItemId.IsNone())
	{
		if (UCampusInventoryComponent* Inventory = InteractingActor ? InteractingActor->FindComponentByClass<UCampusInventoryComponent>() : nullptr)
		{
			Inventory->RemoveItem(RequiredItemId);
		}
	}

	SetOpen(true);
	PlayDoorOpenSound();
	OnDoorOpened.Broadcast(InteractingActor);
	return true;
}

FText UCampusDoorComponent::GetInteractionTextFor(AActor* InteractingActor) const
{
	if (bIsOpen)
	{
		return FText::GetEmpty();
	}

	return HasRequiredItem(InteractingActor) ? InteractionText : LockedInteractionText;
}

void UCampusDoorComponent::SetOpen(bool bNewOpen)
{
	if (bAnimateOwnerOnOpen)
	{
		MakeOwnerMovable();
	}

	bIsOpen = bNewOpen;

	if (bDisableCollisionOnOpen)
	{
		if (AActor* Owner = GetOwner())
		{
			Owner->SetActorEnableCollision(!bIsOpen);
		}
	}

	if (BoundInteractable)
	{
		BoundInteractable->bCanInteract = !bIsOpen;
		BoundInteractable->InteractionText = bIsOpen ? FText::GetEmpty() : InteractionText;
	}

	if (bIsOpen && bAnimateOwnerOnOpen)
	{
		if (const AActor* Owner = GetOwner())
		{
			ClosedOwnerLocation = Owner->GetActorLocation();
			ClosedOwnerRotation = Owner->GetActorRotation();
			CachedOpenPivotLocalOffset = ResolveOpenPivotLocalOffset();
		}
		OpenElapsedSeconds = 0.0f;
		bOpeningOwner = true;
		SetComponentTickEnabled(true);
	}
	else if (!bIsOpen)
	{
		bOpeningOwner = false;
		OpenElapsedSeconds = 0.0f;
		SetComponentTickEnabled(false);
	}

	if (bIsOpen && !TravelLevelName.IsNone() && !bTravelQueued)
	{
		bTravelQueued = true;
		if (UWorld* World = GetWorld())
		{
			if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
			{
				if (APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager)
				{
					CameraManager->StartCameraFade(0.0f, 1.0f, FMath::Max(OpenTravelDelaySeconds, 0.05f), FLinearColor::Black, false, true);
				}
			}

			FTimerHandle TravelTimerHandle;
			World->GetTimerManager().SetTimer(TravelTimerHandle, this, &UCampusDoorComponent::TravelToLevel, FMath::Max(OpenTravelDelaySeconds, 0.05f), false);
		}
	}
}

void UCampusDoorComponent::BindInteractable(UCampusInteractableComponent* Interactable)
{
	if (BoundInteractable)
	{
		BoundInteractable->OnInteracted.RemoveDynamic(this, &UCampusDoorComponent::HandleInteracted);
	}

	BoundInteractable = Interactable;
	if (BoundInteractable)
	{
		BoundInteractable->OnInteracted.AddDynamic(this, &UCampusDoorComponent::HandleInteracted);
		RefreshInteractionText();
	}
}

void UCampusDoorComponent::HandleInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable)
{
	TryOpen(InteractingActor);
}

void UCampusDoorComponent::TravelToLevel()
{
	if (!TravelLevelName.IsNone())
	{
		UGameplayStatics::OpenLevel(this, TravelLevelName);
	}
}

void UCampusDoorComponent::PlayDoorOpenSound()
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || !Owner)
	{
		return;
	}

	USoundBase* SoundToPlay = OpenSoundOverride;
	if (!SoundToPlay)
	{
		if (!DoorOpenSound)
		{
			DoorOpenSound = LoadObject<USoundBase>(nullptr, CampusDoorOpenSoundPath);
			if (!DoorOpenSound)
			{
				UE_LOG(LogTemp, Warning, TEXT("Campus door failed to load open sound: %s."), CampusDoorOpenSoundPath);
				return;
			}
		}
		SoundToPlay = DoorOpenSound;
	}

	UGameplayStatics::PlaySoundAtLocation(World, SoundToPlay, Owner->GetActorLocation(), OpenSoundVolume);
}

bool UCampusDoorComponent::HasRequiredItem(AActor* InteractingActor) const
{
	if (RequiredItemId.IsNone())
	{
		return true;
	}

	const UCampusInventoryComponent* Inventory = InteractingActor ? InteractingActor->FindComponentByClass<UCampusInventoryComponent>() : nullptr;
	return Inventory && Inventory->HasItem(RequiredItemId);
}

void UCampusDoorComponent::RefreshInteractionText(AActor* InteractingActor) const
{
	if (!BoundInteractable)
	{
		return;
	}

	BoundInteractable->bCanInteract = !bIsOpen;
	BoundInteractable->InteractionText = GetInteractionTextFor(InteractingActor);
}

FVector UCampusDoorComponent::ResolveOpenPivotLocalOffset() const
{
	AActor* Owner = GetOwner();
	if (!Owner || !bUseMeshBoundsAsOpenPivot)
	{
		return OpenPivotLocalOffset;
	}

	const UStaticMeshComponent* MeshComponent = Owner->FindComponentByClass<UStaticMeshComponent>();
	if (!MeshComponent || !MeshComponent->GetStaticMesh())
	{
		return OpenPivotLocalOffset;
	}

	FVector LocalMin;
	FVector LocalMax;
	MeshComponent->GetLocalBounds(LocalMin, LocalMax);

	const FVector LocalSize = LocalMax - LocalMin;
	const float PivotSide = BoundsOpenPivotSide < 0.0f ? -1.0f : 1.0f;
	FVector MeshLocalPivot = (LocalMin + LocalMax) * 0.5f;
	if (FMath::Abs(LocalSize.X) >= FMath::Abs(LocalSize.Y))
	{
		MeshLocalPivot.X = PivotSide < 0.0f ? LocalMin.X : LocalMax.X;
	}
	else
	{
		MeshLocalPivot.Y = PivotSide < 0.0f ? LocalMin.Y : LocalMax.Y;
	}

	const FTransform MeshToOwner = MeshComponent->GetComponentTransform().GetRelativeTransform(Owner->GetActorTransform());
	return MeshToOwner.TransformPosition(MeshLocalPivot);
}

void UCampusDoorComponent::MakeOwnerMovable() const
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
}
