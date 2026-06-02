// CampusDeathFog.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusDeathFog.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UBoxComponent;
class UMaterialInterface;
class UProceduralMeshComponent;

/** Actor that reloads the current level when the local player overlaps its fog volume. */
UCLASS()
class GAMEPROJECT_API ACampusDeathFog : public AActor
{
	GENERATED_BODY()

public:
	ACampusDeathFog();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void BeginPlay() override;

private:
	/** Root component used as the local zero origin for all child components. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Death Fog", meta = (AllowPrivateAccess = "true"))
	USceneComponent* SceneRoot;

	/** Visual mesh aligned to the root. Collision is disabled so it cannot block the player. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Death Fog", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* MeshComponent;

	/** Opaque procedural cloud bank that is guaranteed to render at the collision position. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Death Fog", meta = (AllowPrivateAccess = "true"))
	UProceduralMeshComponent* OpaqueFogMesh;

	/** Overlap volume aligned with the visual mesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Death Fog", meta = (AllowPrivateAccess = "true"))
	UBoxComponent* DeathCollision;

	/** Visible local fog color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death Fog|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor FogColor;

	/** Opaque vertex-color material used by the procedural fog mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death Fog|Visual", meta = (AllowPrivateAccess = "true"))
	UMaterialInterface* OpaqueFogMaterial;

	/** Movement speed in Unreal units per second along this actor's forward direction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death Fog|Movement", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float MoveSpeed;

	/** Builds an opaque clustered cloud mesh that fills the death volume. */
	void BuildOpaqueFogMesh();

	/** Handles player entry into the death volume. */
	UFUNCTION()
	void OnOverlapBegin(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComponent,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);
};
