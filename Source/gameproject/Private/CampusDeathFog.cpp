// CampusDeathFog.cpp

#include "CampusDeathFog.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
float CampusFogUnitNoise(int32 Index, float Salt)
{
	const float Value = FMath::Sin(static_cast<float>(Index) * 12.9898f + Salt * 78.233f) * 43758.5453f;
	return FMath::Frac(Value);
}

FLinearColor CampusFogColorVariation(const FLinearColor& BaseColor, int32 Index)
{
	const float Variation = CampusFogUnitNoise(Index, 4.7f) * 0.22f - 0.11f;
	const float Depth = CampusFogUnitNoise(Index, 9.1f) * 0.10f;

	return FLinearColor(
		FMath::Clamp(BaseColor.R + Variation - Depth, 0.04f, 0.75f),
		FMath::Clamp(BaseColor.G + Variation, 0.06f, 0.85f),
		FMath::Clamp(BaseColor.B + Variation - Depth * 0.5f, 0.04f, 0.75f),
		1.0f
	);
}

void AppendEllipsoid(
	TArray<FVector>& Vertices,
	TArray<int32>& Triangles,
	TArray<FVector>& Normals,
	TArray<FVector2D>& UVs,
	TArray<FColor>& Colors,
	TArray<FProcMeshTangent>& Tangents,
	const FVector& Center,
	const FVector& Radius,
	const FLinearColor& Color,
	int32 LatSegments,
	int32 LonSegments)
{
	const int32 BaseVertex = Vertices.Num();

	for (int32 LatIndex = 0; LatIndex <= LatSegments; ++LatIndex)
	{
		const float Theta = UE_PI * static_cast<float>(LatIndex) / static_cast<float>(LatSegments);
		const float Ring = FMath::Sin(Theta);
		const float UnitZ = FMath::Cos(Theta);

		for (int32 LonIndex = 0; LonIndex <= LonSegments; ++LonIndex)
		{
			const float Phi = 2.0f * UE_PI * static_cast<float>(LonIndex) / static_cast<float>(LonSegments);
			const float UnitX = FMath::Cos(Phi) * Ring;
			const float UnitY = FMath::Sin(Phi) * Ring;
			const FVector UnitNormal(UnitX, UnitY, UnitZ);

			Vertices.Add(Center + FVector(UnitX * Radius.X, UnitY * Radius.Y, UnitZ * Radius.Z));
			Normals.Add(UnitNormal.GetSafeNormal());
			UVs.Add(FVector2D(
				static_cast<float>(LonIndex) / static_cast<float>(LonSegments),
				static_cast<float>(LatIndex) / static_cast<float>(LatSegments)
			));
			Colors.Add(Color.ToFColor(true));
			Tangents.Add(FProcMeshTangent(FVector(-FMath::Sin(Phi), FMath::Cos(Phi), 0.0f), false));
		}
	}

	const int32 RowSize = LonSegments + 1;
	for (int32 LatIndex = 0; LatIndex < LatSegments; ++LatIndex)
	{
		for (int32 LonIndex = 0; LonIndex < LonSegments; ++LonIndex)
		{
			const int32 A = BaseVertex + LatIndex * RowSize + LonIndex;
			const int32 B = BaseVertex + (LatIndex + 1) * RowSize + LonIndex;
			const int32 C = BaseVertex + (LatIndex + 1) * RowSize + LonIndex + 1;
			const int32 D = BaseVertex + LatIndex * RowSize + LonIndex + 1;

			Triangles.Add(A);
			Triangles.Add(B);
			Triangles.Add(C);
			Triangles.Add(A);
			Triangles.Add(C);
			Triangles.Add(D);
		}
	}
}
}

ACampusDeathFog::ACampusDeathFog()
{
	PrimaryActorTick.bCanEverTick = true;

	FogColor = FLinearColor(0.18f, 0.31f, 0.24f, 1.0f);
	MoveSpeed = 85.0f;
	OpaqueFogMaterial = nullptr;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SceneRoot->SetMobility(EComponentMobility::Movable);
	SetRootComponent(SceneRoot);

	// Keeps the requested mesh component exactly aligned with the actor origin, but it is not rendered.
	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(SceneRoot);
	MeshComponent->SetMobility(EComponentMobility::Movable);
	MeshComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	MeshComponent->SetRelativeRotation(FRotator::ZeroRotator);
	MeshComponent->SetRelativeScale3D(FVector(1.0f, 20.0f, 20.0f));
	MeshComponent->SetCollisionProfileName(TEXT("NoCollision"));
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetGenerateOverlapEvents(false);
	MeshComponent->SetCastShadow(false);
	MeshComponent->bReceivesDecals = false;
	MeshComponent->SetHiddenInGame(true);
	MeshComponent->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		MeshComponent->SetStaticMesh(CubeMesh.Object);
	}

	OpaqueFogMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("OpaqueFogMesh"));
	OpaqueFogMesh->SetupAttachment(SceneRoot);
	OpaqueFogMesh->SetMobility(EComponentMobility::Movable);
	OpaqueFogMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	OpaqueFogMesh->SetRelativeRotation(FRotator::ZeroRotator);
	OpaqueFogMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
	OpaqueFogMesh->SetCollisionProfileName(TEXT("NoCollision"));
	OpaqueFogMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OpaqueFogMesh->SetGenerateOverlapEvents(false);
	OpaqueFogMesh->SetCastShadow(false);
	OpaqueFogMesh->bReceivesDecals = false;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> VertexColorMaterial(
		TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial")
	);
	if (VertexColorMaterial.Succeeded())
	{
		OpaqueFogMaterial = VertexColorMaterial.Object;
		OpaqueFogMesh->SetMaterial(0, OpaqueFogMaterial);
	}

	DeathCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("DeathCollision"));
	DeathCollision->SetupAttachment(SceneRoot);
	DeathCollision->SetMobility(EComponentMobility::Movable);
	DeathCollision->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	DeathCollision->InitBoxExtent(FVector(50.0f, 1000.0f, 1000.0f));
	DeathCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DeathCollision->SetCollisionObjectType(ECC_WorldDynamic);
	DeathCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	DeathCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	DeathCollision->SetGenerateOverlapEvents(true);

	BuildOpaqueFogMesh();
}

void ACampusDeathFog::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (MoveSpeed > 0.0f)
	{
		AddActorWorldOffset(GetActorForwardVector() * MoveSpeed * DeltaTime, false);
	}
}

void ACampusDeathFog::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	BuildOpaqueFogMesh();
}

void ACampusDeathFog::BeginPlay()
{
	Super::BeginPlay();

	BuildOpaqueFogMesh();
	DeathCollision->OnComponentBeginOverlap.AddDynamic(this, &ACampusDeathFog::OnOverlapBegin);
}

void ACampusDeathFog::BuildOpaqueFogMesh()
{
	if (!OpaqueFogMesh)
	{
		return;
	}

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	Vertices.Reserve(5000);
	Triangles.Reserve(24000);
	Normals.Reserve(5000);
	UVs.Reserve(5000);
	Colors.Reserve(5000);
	Tangents.Reserve(5000);

	int32 PuffIndex = 0;
	for (int32 LayerIndex = 0; LayerIndex < 3; ++LayerIndex)
	{
		const float X = -36.0f + static_cast<float>(LayerIndex) * 36.0f;

		for (int32 RowIndex = 0; RowIndex < 5; ++RowIndex)
		{
			const float BaseZ = -820.0f + static_cast<float>(RowIndex) * 410.0f;

			for (int32 ColumnIndex = 0; ColumnIndex < 6; ++ColumnIndex)
			{
				const float BaseY = -900.0f + static_cast<float>(ColumnIndex) * 360.0f;
				const float StaggerY = (RowIndex % 2 == 0) ? 0.0f : 145.0f;
				const float NoiseY = (CampusFogUnitNoise(PuffIndex, 1.3f) - 0.5f) * 90.0f;
				const float NoiseZ = (CampusFogUnitNoise(PuffIndex, 2.6f) - 0.5f) * 110.0f;

				const FVector Center(
					X + (CampusFogUnitNoise(PuffIndex, 3.2f) - 0.5f) * 28.0f,
					BaseY + StaggerY + NoiseY,
					BaseZ + NoiseZ
				);
				const FVector Radius(
					82.0f + CampusFogUnitNoise(PuffIndex, 5.1f) * 46.0f,
					250.0f + CampusFogUnitNoise(PuffIndex, 6.4f) * 130.0f,
					245.0f + CampusFogUnitNoise(PuffIndex, 7.8f) * 145.0f
				);

				AppendEllipsoid(
					Vertices,
					Triangles,
					Normals,
					UVs,
					Colors,
					Tangents,
					Center,
					Radius,
					CampusFogColorVariation(FogColor, PuffIndex),
					8,
					10
				);

				++PuffIndex;
			}
		}
	}

	// Dense center mass prevents the player from ever looking through an accidental gap.
	for (int32 CenterIndex = 0; CenterIndex < 12; ++CenterIndex)
	{
		const FVector Center(
			(CampusFogUnitNoise(CenterIndex, 10.0f) - 0.5f) * 70.0f,
			-760.0f + static_cast<float>(CenterIndex % 6) * 305.0f,
			-620.0f + static_cast<float>(CenterIndex / 3) * 360.0f
		);
		const FVector Radius(
			120.0f,
			360.0f + CampusFogUnitNoise(CenterIndex, 11.2f) * 100.0f,
			340.0f + CampusFogUnitNoise(CenterIndex, 12.5f) * 120.0f
		);

		AppendEllipsoid(
			Vertices,
			Triangles,
			Normals,
			UVs,
			Colors,
			Tangents,
			Center,
			Radius,
			CampusFogColorVariation(FogColor, PuffIndex + CenterIndex),
			8,
			10
		);
	}

	OpaqueFogMesh->ClearAllMeshSections();
	OpaqueFogMesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);

	if (OpaqueFogMaterial)
	{
		OpaqueFogMesh->SetMaterial(0, OpaqueFogMaterial);
	}
}

void ACampusDeathFog::OnOverlapBegin(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComponent,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!OtherActor)
	{
		return;
	}

	const ACharacter* PlayerCharacter = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (OtherActor == PlayerCharacter)
	{
		if (UWorld* World = GetWorld())
		{
			UGameplayStatics::OpenLevel(this, FName(*World->GetName()));
		}
	}
}
