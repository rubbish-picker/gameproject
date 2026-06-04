#include "CampusLoop1RuntimeSubsystem.h"

#include "CampusEndingPopupWidget.h"
#include "CampusLoop1ExamWidget.h"
#include "CampusLoop1ExamTuningActor.h"
#include "CampusChaserCharacter.h"
#include "CampusDoorComponent.h"
#include "CampusHorrorHUD.h"
#include "CampusHorrorPlayerCharacter.h"
#include "CampusInteractableComponent.h"
#include "CampusInventoryComponent.h"
#include "CampusLoopStateSubsystem.h"
#include "CampusStartMenuWidget.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "CampusPickupComponent.h"
#include "CampusVisionDetectorComponent.h"
#include "Components/BoxComponent.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/GameInstance.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
TAutoConsoleVariable<int32> CVarCampusDebugSkipLoop1(
	TEXT("campus.DebugSkipLoop1"),
	0,
	TEXT("Set to 1 to start classroom directly in loop2 for local debugging."),
	ECVF_Default);

TAutoConsoleVariable<int32> CVarCampusDebugStartHallwayChase(
	TEXT("campus.DebugStartHallwayChase"),
	0,
	TEXT("Set to 1 to open the hallway map and start directly at the chase spawn for local debugging."),
	ECVF_Default);

TAutoConsoleVariable<int32> CVarCampusDebugLoop2Teacher(
	TEXT("campus.DebugLoop2Teacher"),
	0,
	TEXT("Set to 1 to log loop2 teacher patrol and vision diagnostics."),
	ECVF_Default);

TAutoConsoleVariable<int32> CVarCampusDebugLoop2TeacherSelfTest(
	TEXT("campus.DebugLoop2TeacherSelfTest"),
	0,
	TEXT("Set to 1 to log compact pass/fail diagnostics for loop2 teacher vision."),
	ECVF_Default);

TAutoConsoleVariable<int32> CVarCampusDebugLoop2TeacherVisualAxes(
	TEXT("campus.DebugLoop2TeacherVisualAxes"),
	0,
	TEXT("Set to 1 to draw teacher vision, beam, and head facing axes in the world."),
	ECVF_Default);

TAutoConsoleVariable<int32> CVarCampusDebugLoop2TeacherAutoScreenshot(
	TEXT("campus.DebugLoop2TeacherAutoScreenshot"),
	0,
	TEXT("Set to 1 to save one screenshot after loop2 teacher debug axes are drawn."),
	ECVF_Default);

TAutoConsoleVariable<int32> CVarCampusEnableLoop2HallwayBgm(
	TEXT("campus.EnableLoop2HallwayBgm"),
	1,
	TEXT("Set to 1 to keep loop2 music playing in the hallway, fade out layer1, and fade in layer3."),
	ECVF_Default);

static bool CampusCommandLineFlagEnabled(const TCHAR* FlagName)
{
	return FlagName && FParse::Param(FCommandLine::Get(), FlagName);
}

static bool CampusShouldSkipLoop1()
{
	return CVarCampusDebugSkipLoop1.GetValueOnGameThread() != 0
		|| CampusCommandLineFlagEnabled(TEXT("CampusDebugSkipLoop1"));
}

static bool CampusShouldStartHallwayChase()
{
	return CVarCampusDebugStartHallwayChase.GetValueOnGameThread() != 0
		|| CampusCommandLineFlagEnabled(TEXT("CampusDebugStartHallwayChase"));
}

static bool CampusShouldLogLoop2Teacher()
{
	return CVarCampusDebugLoop2Teacher.GetValueOnGameThread() != 0
		|| CampusCommandLineFlagEnabled(TEXT("CampusDebugLoop2Teacher"));
}

static bool CampusShouldRunLoop2TeacherSelfTest()
{
	return CVarCampusDebugLoop2TeacherSelfTest.GetValueOnGameThread() != 0
		|| CampusCommandLineFlagEnabled(TEXT("CampusDebugLoop2TeacherSelfTest"));
}

static bool CampusIsHallwayMap(const UWorld* World)
{
	return World && World->GetMapName().Contains(TEXT("zoulang"));
}

static bool CampusShouldDrawLoop2TeacherVisualAxes()
{
	return CVarCampusDebugLoop2TeacherVisualAxes.GetValueOnGameThread() != 0
		|| CampusCommandLineFlagEnabled(TEXT("CampusDebugLoop2TeacherVisualAxes"));
}

static bool CampusShouldAutoScreenshotLoop2Teacher()
{
	return CVarCampusDebugLoop2TeacherAutoScreenshot.GetValueOnGameThread() != 0
		|| CampusCommandLineFlagEnabled(TEXT("CampusDebugLoop2TeacherAutoScreenshot"));
}

static bool CampusShouldUseLoop2TeacherSideScreenshot()
{
	return CampusCommandLineFlagEnabled(TEXT("CampusDebugLoop2TeacherSideScreenshot"));
}

static bool CampusShouldPlayLoop2HallwayBgm()
{
	return CVarCampusEnableLoop2HallwayBgm.GetValueOnGameThread() != 0
		|| CampusCommandLineFlagEnabled(TEXT("CampusEnableLoop2HallwayBgm"));
}

constexpr int32 CampusLoop1StepCount = 10;
constexpr float CampusLoop1TimeLimitSeconds = 20.0f;
constexpr float CampusLoop1ExamEyeCloseSeconds = 1.0f;
constexpr float CampusLoop1ExamEyeOpenSeconds = 1.0f;
const TCHAR* CampusLoop1SpawnMarkerName = TEXT("Loop1SpawnHelper");
const TCHAR* CampusLoop1DeskLookMarkerName = TEXT("Loop1DeskLookHelper");
const TCHAR* CampusLoop1ExamEntryMarkerName = TEXT("Loop1ExamEntryHelper");
const TCHAR* CampusLoop1ExamEntryActorName = TEXT("Loop1ExamEntryActor");
const TCHAR* CampusLoop2SpawnMarkerName = TEXT("Loop2SpawnHelper");
const TCHAR* CampusLoop2DeskLookMarkerName = TEXT("Loop2LookHelper");
const TCHAR* CampusLoop1OverheadCameraName = TEXT("Loop1OverheadCamera");
const TCHAR* CampusLoop1RuntimeExamTuningActorName = TEXT("Loop1ExamTuning");
const FVector CampusLoop1StartLocation(290.0f, 160.0f, 92.0f);
const FVector CampusLoop1ExamEntryLocation(430.0f, 30.0f, 92.0f);
const FVector CampusLoop1DeskFocus(350.0f, 160.0f, 115.0f);
const FVector CampusLoop1SeatedLocation(290.0f, 160.0f, 92.0f);
const FVector CampusLoop1AfterExamLocation(290.0f, 160.0f, 92.0f);
const TCHAR* CampusLoop2PlacedKeyLabel = TEXT("SM_Keys_c");
const TCHAR* CampusLoop2RuntimePlacedKeyActorName = TEXT("Loop2CabinetClassroomKey");
const TCHAR* CampusLoop2PlacedKeyMeshPath = TEXT("/Game/Survival_Horror_Props_Pack/Meshes/Keys/SM_Keys_c.SM_Keys_c");
const FName CampusLoop2PasswordNoteItemId(TEXT("PasswordNote"));
const FName CampusLoop2ClassroomKeyItemId(TEXT("ClassroomKey"));
const TCHAR* CampusHallwayExitMarkerActorName = TEXT("HallwayExitMarker");
const TCHAR* CampusLoop2PasswordNoteActorName = TEXT("CampusLoop2PasswordNote");
const TCHAR* CampusLoop2PasswordNoteMeshPath = TEXT("/Game/VOL19_Office/Meshes/LP/SM_Stationary_Set_01w.SM_Stationary_Set_01w");
const TCHAR* CampusLoop2CabinetDoorLabel = TEXT("SM_Podium_02_Door3");
const FVector CampusLoop2PasswordNoteLocation(505.0f, 220.0f, 4.0f);
const FRotator CampusLoop2PasswordNoteRotation(0.0f, 22.0f, 0.0f);
const FVector CampusLoop2PasswordNoteScale(1.65f, 1.65f, 1.65f);
const FVector CampusLoop2CabinetDoorClosedLocation(-622.0f, 269.0f, 98.0f);
const FRotator CampusLoop2CabinetDoorClosedRotation(0.0f, -90.0f, 0.0f);
const FVector CampusLoop2CabinetKeyLocation(-652.0f, 286.0f, 4.0f);
const FRotator CampusLoop2CabinetKeyRotation(0.0f, -35.0f, 0.0f);
const FVector CampusLoop2CabinetKeyScale(1.2f, 1.2f, 1.2f);
constexpr float CampusLoop2PickupFloorZ = 2.0f;
const TCHAR* CampusLoop2DoorLabels[] = { TEXT("Door_01_SM"), TEXT("Door_01_SM2") };
const FName CampusLoop2HallwayLevelName(TEXT("/Game/zoulang"));
const FName CampusEndingReturnLevelName(TEXT("/Game/inclassroom"));
const TCHAR* CampusLoop2CabinetDoorSoundPath = TEXT("/Game/Sound/doormetal.doormetal");
const TCHAR* CampusLoop2BreakSoundPath = TEXT("/Game/Sound/break.break");
const TCHAR* CampusLoop2EarringSoundPath = TEXT("/Game/Sound/earring.earring");
const TCHAR* CampusLoop2LampFlashSoundPath = TEXT("/Game/Sound/flash.flash");
const TCHAR* CampusLoop2BgmLayer1SoundPath = TEXT("/Game/Music/loop2layer1.loop2layer1");
const TCHAR* CampusLoop2BgmLayer2SoundPath = TEXT("/Game/Music/loop2layer2.loop2layer2");
const TCHAR* CampusLoop2BgmLayer3SoundPath = TEXT("/Game/Music/loop2layer3.loop2layer3");
const TCHAR* CampusLoop1ExamStartBellSoundPath = TEXT("/Game/Sound/exam_start_bell.exam_start_bell");
const TCHAR* CampusLoop1ExamEndBellSoundPath = TEXT("/Game/Sound/exam_end_bell.exam_end_bell");
const TCHAR* CampusLoop1ExamWritingSoundPath = TEXT("/Game/Sound/writing_sound.writing_sound");
constexpr float CampusLoop2LampFlashVolume = 0.62f;
constexpr float CampusLoop2LampFlashChance = 0.45f;
constexpr float CampusLoop2LampFlashMinInterval = 0.85f;
const FLinearColor CampusLoop2PasswordNoteHintLightColor(1.0f, 0.055f, 0.025f, 1.0f);
constexpr float CampusLoop2PasswordNoteHintLightIntensity = 165.0f;
constexpr float CampusLoop2PasswordNoteHintLightRadius = 95.0f;
const TCHAR* CampusLoop2PasswordNoteHintConeComponentName = TEXT("Loop2PasswordNoteHintCone");
constexpr float CampusLoop2BgmLayer1Volume = 0.72f;
constexpr float CampusLoop2BgmLayer2Volume = 0.34f;
constexpr float CampusLoop2BgmLayer3Volume = 0.48f;
constexpr float CampusLoop2BgmLayer1FadeOutSeconds = 2.6f;
constexpr float CampusLoop2BgmLayer3FadeInSeconds = 2.8f;
constexpr float CampusLoop2BgmLayer2KeepAliveVolume = 0.001f;
constexpr float CampusLoop2BgmLayer3KeepAliveVolume = 0.001f;
constexpr float CampusLoop2BgmLayer2FadeUpSpeed = 3.8f;
constexpr float CampusLoop2BgmLayer2FadeDownSpeed = 5.5f;
constexpr float CampusLoop2BgmLayerFadeSeconds = 0.35f;
constexpr float CampusLoop2EarringBaseVolume = 2.0f;
constexpr float CampusLoop2EarringNearFullExtraVolume = 2.35f;
constexpr float CampusHallwayExitHoldDurationSeconds = 2.0f;
constexpr float CampusHallwayExitPromptDistance = 260.0f;
constexpr float CampusLoop2EarringNearFullStartRatio = 0.55f;
constexpr float CampusLoop2EarringDeathTailSeconds = 1.35f;
constexpr float CampusLoop2EarringStopFadeOutSeconds = 0.35f;
constexpr float CampusLoop2EarringResetFadeOutSeconds = 0.85f;
const FLinearColor CampusLoop2LightColor(1.0f, 0.07f, 0.025f, 1.0f);
constexpr float CampusLoop2LightIntensityMultiplier = 0.48f;
const FLinearColor CampusLoop2AmbientColor(0.70f, 0.045f, 0.035f, 1.0f);
const FLinearColor CampusLoop2PracticalLightColor(1.0f, 0.20f, 0.07f, 1.0f);
const FLinearColor CampusLoop2DangerLightColor(1.0f, 0.04f, 0.015f, 1.0f);
const FName CampusLoop2LampLightComponentName(TEXT("CampusLoop2LampFlickerLight"));
const TCHAR* CampusLoop2LampOffMeshPath = TEXT("/Game/JapaneseSchool/JapaneseSchool/Meshes/Light/SM_Lamp_02.SM_Lamp_02");
const FVector CampusLoop2LampOffMeshRelativeScale(1.125f, 2.04f, 1.26f);
const FLinearColor CampusLoop2LampLightColor(1.0f, 0.16f, 0.055f, 1.0f);
const FLinearColor CampusLoop2LampDangerRedColor(1.0f, 0.015f, 0.005f, 1.0f);
constexpr float CampusLoop2LampLightIntensity = 2600.0f;
constexpr float CampusLoop2LampLightRadius = 460.0f;
constexpr float CampusLoop2LampLightVerticalOffset = -35.0f;
constexpr float CampusLoop2LampSpotInnerAngle = 34.0f;
constexpr float CampusLoop2LampSpotOuterAngle = 72.0f;
constexpr float CampusLoop2LampFlickerInterval = 0.045f;
constexpr float CampusLoop2LampFlickerMinScale = 0.0f;
constexpr float CampusLoop2LampFlickerMaxScale = 1.0f;
const FName CampusTraversalCollisionComponentName(TEXT("CampusTraversalCollision"));
const FName CampusLoop2VisionFogActorName(TEXT("CampusLoop2VisionFog"));
const TCHAR* CampusLoop2TeacherActorName = TEXT("Loop2TeacherActor");
const TCHAR* CampusHallwayPreviewTeacherActorName = TEXT("HallwayPreviewTeacher");
const TCHAR* CampusHallwayTeacherVisionTriggerActorName = TEXT("HallwayTeacherVisionTrigger");
const TCHAR* CampusHallwayTeacherTrapDoorActorLabel = TEXT("SM_Classroom_Door_01_R3");
const TCHAR* CampusLoop2TeacherMeshPath = TEXT("/Game/Characters/Teacher/SK_Teacher.SK_Teacher");
const TCHAR* CampusLoop2TeacherLookAroundAnimPath = TEXT("/Game/Characters/Teacher/A_Teacher_Look_Around.A_Teacher_Look_Around");
const FVector CampusLoop2TeacherLocation(835.0f, 115.0f, 2.0f);
const FVector CampusLoop2TeacherScale(1.0f, 1.0f, 1.0f);
const FRotator CampusLoop2TeacherMeshRelativeRotation(0.0f, 0.0f, 0.0f);
const FRotator CampusLoop2TeacherVisionBeamRelativeRotation(0.0f, 0.0f, 0.0f);
constexpr float CampusLoop2TeacherFaceVisionForwardOffset = 0.0f;
constexpr float CampusLoop2TeacherDetectionDistance = 1800.0f;
constexpr float CampusLoop2TeacherHorizontalAngle = 55.0f;
constexpr float CampusLoop2TeacherVerticalAngle = CampusLoop2TeacherHorizontalAngle;
constexpr float CampusLoop2TeacherEyeHeightOffset = 152.0f;
constexpr float CampusLoop2TeacherDetectionInterval = 0.08f;
constexpr float CampusLoop2TeacherCapsuleRadius = 28.0f;
constexpr float CampusLoop2TeacherCapsuleHalfHeight = 88.0f;
constexpr float CampusLoop2TeacherMaxPatrolDeltaTime = 0.05f;
constexpr float CampusLoop2TeacherTurnSpeedDegreesPerSecond = 15.0f;
constexpr float CampusLoop2TeacherSweepHalfAngleDegrees = 45.0f;
constexpr float CampusLoop2TeacherSweepAngleToleranceDegrees = 0.5f;
constexpr float CampusLoop2TeacherLookAroundPlayRate = 0.55f;
constexpr float CampusLoop2TeacherDiagnosticsInterval = 0.25f;
constexpr float CampusLoop2TeacherDebugScreenshotDelay = 1.25f;
constexpr float CampusLoop2TeacherTeleportSlack = 8.0f;
constexpr float CampusLoop2TeacherVisualTeleportSlack = 35.0f;
constexpr float CampusLoop2TeacherOrientationMismatchDegrees = 8.0f;
constexpr float CampusLoop2TeacherGameplayDirectionMismatchDegrees = 5.0f;
constexpr float CampusLoop2TeacherConeMismatchDegrees = 3.0f;
constexpr float CampusLoop2TeacherInitialGraceSeconds = 0.0f;
constexpr float CampusLoop2TeacherResetDelaySeconds = 0.6f;
constexpr float CampusLoop2TeacherSuspicionGainPerSecond = 0.46f;
constexpr float CampusLoop2TeacherSuspicionLossPerSecond = 0.32f;
constexpr float CampusLoop2TeacherSuspicionFadeOutThreshold = 0.015f;
constexpr float CampusHallwayTeacherSuspicionGainMultiplier = 2.0f;
constexpr float CampusLoop2TeacherVisionConeOpacity = 0.012f;
constexpr int32 CampusLoop2TeacherVisionConeSegments = 28;
const FLinearColor CampusLoop2TeacherVisionConeColor(0.95f, 0.18f, 0.08f, CampusLoop2TeacherVisionConeOpacity);
const TCHAR* CampusLoop2TeacherVisionConeMaterialPath = TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent");
const FLinearColor CampusLoop3LightColor(0.72f, 0.78f, 0.92f, 1.0f);
constexpr float CampusLoop3LightIntensityMultiplier = 0.92f;

TWeakObjectPtr<UAudioComponent> CampusLoop2PersistentBgmLayer1Audio;
TWeakObjectPtr<UAudioComponent> CampusLoop2PersistentBgmLayer2Audio;
TWeakObjectPtr<UAudioComponent> CampusLoop2PersistentBgmLayer3Audio;
double CampusLoop2PersistentBgmLoopStartTime = 0.0;
float CampusLoop2PersistentBgmLoopDuration = 0.0f;
bool bCampusLoop2PersistentBgmHallwayActive = false;

static void CampusStopPersistentLoop2BgmAudio()
{
	TWeakObjectPtr<UAudioComponent>* PersistentAudioRefs[] =
	{
		&CampusLoop2PersistentBgmLayer1Audio,
		&CampusLoop2PersistentBgmLayer2Audio,
		&CampusLoop2PersistentBgmLayer3Audio
	};
	for (TWeakObjectPtr<UAudioComponent>* PersistentAudioRef : PersistentAudioRefs)
	{
		if (PersistentAudioRef && PersistentAudioRef->IsValid())
		{
			PersistentAudioRef->Get()->Stop();
		}
		if (PersistentAudioRef)
		{
			*PersistentAudioRef = nullptr;
		}
	}
	CampusLoop2PersistentBgmLoopStartTime = 0.0;
	CampusLoop2PersistentBgmLoopDuration = 0.0f;
	bCampusLoop2PersistentBgmHallwayActive = false;
}

static FRotator CampusLoop2TeacherInitialRotation()
{
	return FRotator(0.0f, 90.0f, 0.0f);
}

static FRotator CampusLoop2LampOffMeshRelativeRotation(const FVector& LampLocation)
{
	if (LampLocation.X > 700.0f)
	{
		return FRotator(0.0f, 180.0f, 0.0f);
	}

	if (LampLocation.X < -350.0f)
	{
		return FRotator(0.0f, 0.0f, 0.0f);
	}

	if (LampLocation.Y < 100.0f)
	{
		return FRotator(0.0f, -90.0f, 0.0f);
	}

	return FRotator(0.0f, 90.0f, 0.0f);
}

static FQuat CampusLoop2TeacherVisionRelativeRotation()
{
	const FQuat YawCorrection = FQuat(FVector::UpVector, FMath::DegreesToRadians(-90.0f));
	const FVector CorrectedRight = YawCorrection.RotateVector(FVector::RightVector);
	const FQuat PitchCorrection = FQuat(CorrectedRight, FMath::DegreesToRadians(-90.0f));
	return (PitchCorrection * YawCorrection).GetNormalized();
}

static FRotator CampusLoop2TeacherVisionBaseRelativeRotation()
{
	return CampusLoop2TeacherVisionRelativeRotation().Rotator();
}

static void CampusBuildLoop2TeacherVisionConeMesh(UProceduralMeshComponent* ConeComponent)
{
	if (!ConeComponent)
	{
		return;
	}

	const float ConeLength = CampusLoop2TeacherDetectionDistance;
	const float HalfWidth = FMath::Tan(FMath::DegreesToRadians(CampusLoop2TeacherHorizontalAngle * 0.5f)) * ConeLength;
	const float HalfHeight = FMath::Tan(FMath::DegreesToRadians(CampusLoop2TeacherVerticalAngle * 0.5f)) * ConeLength;
	const int32 SegmentCount = FMath::Max(8, CampusLoop2TeacherVisionConeSegments);

	TArray<FVector> Vertices;
	Vertices.Reserve(SegmentCount + 1);
	Vertices.Add(FVector::ZeroVector);
	for (int32 SegmentIndex = 0; SegmentIndex < SegmentCount; ++SegmentIndex)
	{
		const float AngleRadians = (static_cast<float>(SegmentIndex) / static_cast<float>(SegmentCount)) * 2.0f * PI;
		Vertices.Add(FVector(ConeLength, FMath::Cos(AngleRadians) * HalfWidth, FMath::Sin(AngleRadians) * HalfHeight));
	}

	TArray<int32> Triangles;
	Triangles.Reserve(SegmentCount * 6);
	for (int32 SegmentIndex = 0; SegmentIndex < SegmentCount; ++SegmentIndex)
	{
		const int32 CurrentVertex = SegmentIndex + 1;
		const int32 NextVertex = ((SegmentIndex + 1) % SegmentCount) + 1;
		Triangles.Add(0);
		Triangles.Add(CurrentVertex);
		Triangles.Add(NextVertex);
		Triangles.Add(NextVertex);
		Triangles.Add(CurrentVertex);
		Triangles.Add(0);
	}

	TArray<FVector> Normals;
	Normals.Init(FVector::ZeroVector, Vertices.Num());
	TArray<FVector2D> UVs;
	UVs.Init(FVector2D::ZeroVector, Vertices.Num());
	TArray<FLinearColor> VertexColors;
	VertexColors.Init(CampusLoop2TeacherVisionConeColor, Vertices.Num());
	TArray<FProcMeshTangent> Tangents;
	Tangents.Init(FProcMeshTangent(), Vertices.Num());

	ConeComponent->ClearAllMeshSections();
	ConeComponent->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, VertexColors, Tangents, false);
}

static UProceduralMeshComponent* CampusFindLoop2TeacherVisionConeComponent(AActor* TeacherActor)
{
	if (!TeacherActor)
	{
		return nullptr;
	}

	TArray<UProceduralMeshComponent*> ExistingVisionConeComponents;
	TeacherActor->GetComponents<UProceduralMeshComponent>(ExistingVisionConeComponents);
	for (UProceduralMeshComponent* ExistingVisionConeComponent : ExistingVisionConeComponents)
	{
		if (ExistingVisionConeComponent && ExistingVisionConeComponent->GetFName() == FName(TEXT("Loop2TeacherVisionCone")))
		{
			return ExistingVisionConeComponent;
		}
	}

	return nullptr;
}

static UProceduralMeshComponent* CampusEnsureLoop2TeacherVisionConeComponent(AActor* TeacherActor, USceneComponent* VisionPivot)
{
	if (!TeacherActor)
	{
		return nullptr;
	}

	UProceduralMeshComponent* VisionConeComponent = CampusFindLoop2TeacherVisionConeComponent(TeacherActor);
	if (!VisionConeComponent)
	{
		VisionConeComponent = NewObject<UProceduralMeshComponent>(TeacherActor, TEXT("Loop2TeacherVisionCone"));
		VisionConeComponent->SetupAttachment(VisionPivot ? VisionPivot : TeacherActor->GetRootComponent());
		VisionConeComponent->RegisterComponent();
		TeacherActor->AddInstanceComponent(VisionConeComponent);
	}

	return VisionConeComponent;
}

static void CampusApplyLoop2TeacherVisionMaterial(UProceduralMeshComponent* MeshComponent, const FLinearColor& Color, float Opacity)
{
	if (!MeshComponent)
	{
		return;
	}

	if (UMaterialInterface* VisionMaterial = LoadObject<UMaterialInterface>(nullptr, CampusLoop2TeacherVisionConeMaterialPath))
	{
		UMaterialInstanceDynamic* DynamicVisionMaterial = MeshComponent->CreateDynamicMaterialInstance(0, VisionMaterial);
		if (DynamicVisionMaterial)
		{
			DynamicVisionMaterial->SetVectorParameterValue(TEXT("Color"), Color);
			DynamicVisionMaterial->SetVectorParameterValue(TEXT("BaseColor"), Color);
			DynamicVisionMaterial->SetVectorParameterValue(TEXT("Tint"), Color);
			DynamicVisionMaterial->SetScalarParameterValue(TEXT("Opacity"), Opacity);
			DynamicVisionMaterial->SetScalarParameterValue(TEXT("Alpha"), Opacity);
		}
		else
		{
			MeshComponent->SetMaterial(0, VisionMaterial);
		}
	}
}

static FRotator CampusRuntimeLookAtYaw(const FVector& From, const FVector& To)
{
	const FVector FlatDirection(To.X - From.X, To.Y - From.Y, 0.0f);
	return FlatDirection.IsNearlyZero() ? FRotator::ZeroRotator : FlatDirection.Rotation();
}

static FRotator CampusRuntimeLookAtView(const FVector& From, const FVector& To)
{
	return (To - From).Rotation();
}

static ACampusHorrorPlayerCharacter* EnsureCampusPlayerCharacter(UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0);
	if (!PlayerController)
	{
		return nullptr;
	}

	if (ACampusHorrorPlayerCharacter* ExistingCampusCharacter = Cast<ACampusHorrorPlayerCharacter>(PlayerController->GetPawn()))
	{
		return ExistingCampusCharacter;
	}

	APawn* ExistingPawn = PlayerController->GetPawn();
	const FVector SpawnLocation = ExistingPawn ? ExistingPawn->GetActorLocation() : FVector::ZeroVector;
	const FRotator SpawnRotation = ExistingPawn ? ExistingPawn->GetActorRotation() : FRotator::ZeroRotator;

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	ACampusHorrorPlayerCharacter* NewCampusCharacter = World->SpawnActor<ACampusHorrorPlayerCharacter>(
		ACampusHorrorPlayerCharacter::StaticClass(),
		SpawnLocation,
		SpawnRotation,
		SpawnParameters);
	if (!NewCampusCharacter)
	{
		return nullptr;
	}

	PlayerController->Possess(NewCampusCharacter);
	PlayerController->SetControlRotation(SpawnRotation);

	if (ExistingPawn)
	{
		ExistingPawn->Destroy();
	}

	return NewCampusCharacter;
}

static void ApplyLoop1ExamTuningOverrides(UWorld* World)
{
	if (!World)
	{
		return;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	ACampusLoop1ExamTuningActor* TuningActor = nullptr;
	for (AActor* Actor : AllActors)
	{
		if (Actor && Actor->GetName() == CampusLoop1RuntimeExamTuningActorName)
		{
			TuningActor = Cast<ACampusLoop1ExamTuningActor>(Actor);
			break;
		}
	}

	if (!TuningActor)
	{
		return;
	}

	TuningActor->PreviewLeadSeconds = 1.0f;
	TuningActor->PreviewStartScale = 2.0f;
	TuningActor->HoldRequiredSeconds = 0.75f;
	TuningActor->DragRequiredDistance = 150.0f;

	TuningActor->HoldRequiredSeconds1 = 0.75f;
	TuningActor->HoldRequiredSeconds2 = 0.75f;
	TuningActor->HoldRequiredSeconds3 = 0.75f;
	TuningActor->HoldRequiredSeconds4 = 0.75f;
	TuningActor->HoldRequiredSeconds5 = 0.75f;
	TuningActor->HoldRequiredSeconds6 = 0.75f;
	TuningActor->HoldRequiredSeconds7 = 0.75f;
	TuningActor->HoldRequiredSeconds8 = 0.75f;
	TuningActor->HoldRequiredSeconds9 = 0.75f;
	TuningActor->HoldRequiredSeconds10 = 0.75f;

	TuningActor->ButtonInteractionType1 = ECampusLoop1ConfiguredInteractionType::Click;
	TuningActor->ButtonInteractionType2 = ECampusLoop1ConfiguredInteractionType::Click;
	TuningActor->ButtonInteractionType3 = ECampusLoop1ConfiguredInteractionType::Click;
	TuningActor->ButtonInteractionType4 = ECampusLoop1ConfiguredInteractionType::Drag;
	TuningActor->ButtonInteractionType5 = ECampusLoop1ConfiguredInteractionType::Drag;
	TuningActor->ButtonInteractionType6 = ECampusLoop1ConfiguredInteractionType::Hold;
	TuningActor->ButtonInteractionType7 = ECampusLoop1ConfiguredInteractionType::Click;
	TuningActor->ButtonInteractionType8 = ECampusLoop1ConfiguredInteractionType::Click;
	TuningActor->ButtonInteractionType9 = ECampusLoop1ConfiguredInteractionType::Hold;
	TuningActor->ButtonInteractionType10 = ECampusLoop1ConfiguredInteractionType::Drag;

	TuningActor->ButtonPosition1 = FVector2D(0.30f, 0.30f);
	TuningActor->ButtonPosition2 = FVector2D(0.70f, 0.30f);
	TuningActor->ButtonPosition3 = FVector2D(0.50f, 0.70f);
	TuningActor->ButtonPosition4 = FVector2D(0.30f, 0.30f);
	TuningActor->ButtonPosition5 = FVector2D(0.70f, 0.30f);
	TuningActor->ButtonPosition6 = FVector2D(0.50f, 0.70f);
	TuningActor->ButtonPosition7 = FVector2D(0.30f, 0.30f);
	TuningActor->ButtonPosition8 = FVector2D(0.70f, 0.30f);
	TuningActor->ButtonPosition9 = FVector2D(0.50f, 0.60f);
	TuningActor->ButtonPosition10 = FVector2D(0.30f, 0.80f);

	TuningActor->DragTargetPosition1 = FVector2D(0.45f, 0.18f);
	TuningActor->DragTargetPosition2 = FVector2D(0.42f, 0.18f);
	TuningActor->DragTargetPosition3 = FVector2D(0.69f, 0.18f);
	TuningActor->DragTargetPosition4 = FVector2D(0.30f, 0.50f);
	TuningActor->DragTargetPosition5 = FVector2D(0.70f, 0.50f);
	TuningActor->DragTargetPosition6 = FVector2D(0.42f, 0.68f);
	TuningActor->DragTargetPosition7 = FVector2D(0.96f, 0.18f);
	TuningActor->DragTargetPosition8 = FVector2D(0.96f, 0.68f);
	TuningActor->DragTargetPosition9 = FVector2D(0.28f, 0.93f);
	TuningActor->DragTargetPosition10 = FVector2D(0.70f, 0.80f);
}

static FVector CampusLoop2TeacherRootLocationFromFootPoint(const FVector& FootPoint)
{
	return FVector(FootPoint.X, FootPoint.Y, FootPoint.Z + CampusLoop2TeacherCapsuleHalfHeight);
}

static FVector CampusLoop2TeacherEyeRelativeLocation()
{
	return FVector(0.0f, 0.0f, CampusLoop2TeacherEyeHeightOffset - CampusLoop2TeacherCapsuleHalfHeight);
}

static FVector CampusLoop2TeacherStableEyeLocation(const AActor* TeacherActor)
{
	return TeacherActor
		? TeacherActor->GetActorLocation() + CampusLoop2TeacherEyeRelativeLocation()
		: FVector::ZeroVector;
}

static float CampusHorizontalAngleBetween(const FVector& A, const FVector& B)
{
	const FVector FlatA(A.X, A.Y, 0.0f);
	const FVector FlatB(B.X, B.Y, 0.0f);
	if (FlatA.IsNearlyZero() || FlatB.IsNearlyZero())
	{
		return 999.0f;
	}

	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(FlatA.GetSafeNormal(), FlatB.GetSafeNormal()), -1.0f, 1.0f)));
}

static float CampusAngleBetween(const FVector& A, const FVector& B)
{
	if (A.IsNearlyZero() || B.IsNearlyZero())
	{
		return 999.0f;
	}

	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A.GetSafeNormal(), B.GetSafeNormal()), -1.0f, 1.0f)));
}

static FVector CampusLoop2TeacherBeamVisualForward(const USpotLightComponent* BeamComponent)
{
	return BeamComponent ? BeamComponent->GetForwardVector().GetSafeNormal() : FVector::ZeroVector;
}

static bool CampusFindTeacherReferenceTransform(const USkeletalMeshComponent* MeshComponent, FTransform& OutTransform, FName& OutName)
{
	if (!MeshComponent)
	{
		return false;
	}

	const FName CandidateNames[] = {
		TEXT("Head"),
		TEXT("head"),
		TEXT("mixamorig:Head"),
		TEXT("mixamorig_Head"),
		TEXT("Bip001-Head"),
		TEXT("Bip001 Head"),
		TEXT("Neck"),
		TEXT("neck"),
		TEXT("mixamorig:Neck"),
		TEXT("neck_01"),
		TEXT("headSocket"),
		TEXT("HeadSocket"),
		TEXT("Eyes"),
		TEXT("eyes")
	};

	for (const FName& CandidateName : CandidateNames)
	{
		if (MeshComponent->DoesSocketExist(CandidateName))
		{
			OutTransform = MeshComponent->GetSocketTransform(CandidateName, RTS_World);
			OutName = CandidateName;
			return true;
		}

		if (MeshComponent->GetBoneIndex(CandidateName) != INDEX_NONE)
		{
			OutTransform = FTransform(MeshComponent->GetBoneQuaternion(CandidateName), MeshComponent->GetBoneLocation(CandidateName));
			OutName = CandidateName;
			return true;
		}
	}

	return false;
}

AActor* FindActorByName(UWorld* World, const TCHAR* ActorName)
{
	if (!World || !ActorName)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (Actor && Actor->GetName() == ActorName)
		{
			return Actor;
		}
	}

	return nullptr;
}

AActor* FindActorByNameOrLabel(UWorld* World, const TCHAR* ActorName)
{
	if (!World || !ActorName)
	{
		return nullptr;
	}

	const FString TargetName(ActorName);
	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		if (Actor->GetName().Equals(TargetName, ESearchCase::CaseSensitive)
			|| Actor->GetActorNameOrLabel().Equals(TargetName, ESearchCase::CaseSensitive))
		{
			return Actor;
		}
	}

	return nullptr;
}

FVector ResolveLoop1MarkerLocation(UWorld* World, const TCHAR* ActorName, const FVector& FallbackLocation)
{
	if (AActor* Marker = FindActorByName(World, ActorName))
	{
		return Marker->GetActorLocation();
	}

	return FallbackLocation;
}

FVector ResolveLoop1PawnLocationFromFootPoint(const APawn* Pawn, const FVector& FootPoint)
{
	if (const ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		if (const UCapsuleComponent* CapsuleComponent = Character->GetCapsuleComponent())
		{
			return FootPoint + FVector(0.0f, 0.0f, CapsuleComponent->GetScaledCapsuleHalfHeight());
		}
	}

	return FootPoint;
}

void PlacePlayerAtLoop2Spawn(UWorld* World)
{
	APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!Pawn)
	{
		return;
	}

	const FVector TargetFootPoint = ResolveLoop1MarkerLocation(World, CampusLoop2SpawnMarkerName, CampusLoop1AfterExamLocation);
	const FVector TargetLocation = ResolveLoop1PawnLocationFromFootPoint(Pawn, TargetFootPoint);
	const FVector DeskFocusLocation = ResolveLoop1MarkerLocation(World, CampusLoop2DeskLookMarkerName, CampusLoop1DeskFocus);
	const FRotator BodyRotation = CampusRuntimeLookAtYaw(TargetLocation, DeskFocusLocation);
	const FRotator ViewRotation = CampusRuntimeLookAtView(TargetLocation + FVector(0.0f, 0.0f, 50.0f), DeskFocusLocation);
	Pawn->SetActorEnableCollision(true);
	Pawn->SetActorLocation(TargetLocation, false, nullptr, ETeleportType::TeleportPhysics);
	Pawn->SetActorRotation(BodyRotation);
	if (ACampusHorrorPlayerCharacter* CampusCharacter = Cast<ACampusHorrorPlayerCharacter>(Pawn))
	{
		CampusCharacter->SetExamSeatedCamera(false);
		CampusCharacter->SetSprinting(false);
	}
	if (AController* Controller = Pawn->GetController())
	{
		Controller->SetControlRotation(ViewRotation);
	}
}

bool CampusActorMatchesAnyToken(const AActor* Actor, const TArray<FString>& Tokens)
{
	if (!Actor)
	{
		return false;
	}

	FString SearchText = Actor->GetName() + TEXT(" ") + Actor->GetActorNameOrLabel();
	if (const UStaticMeshComponent* StaticMeshComponent = Actor->FindComponentByClass<UStaticMeshComponent>())
	{
		if (const UStaticMesh* StaticMesh = StaticMeshComponent->GetStaticMesh())
		{
			SearchText += TEXT(" ");
			SearchText += StaticMesh->GetName();
		}
	}

	for (const FString& Token : Tokens)
	{
		if (SearchText.Contains(Token, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}

	return false;
}
}

void UCampusLoop1RuntimeSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (!ShouldRunInWorld(InWorld) || bStarted)
	{
		return;
	}

	bStarted = true;
	UE_LOG(LogTemp, Log, TEXT("Campus Loop1 runtime started in map %s."), *InWorld.GetMapName());
	if (UGameInstance* GameInstance = InWorld.GetGameInstance())
	{
		if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance->GetSubsystem<UCampusLoopStateSubsystem>())
		{
			LoopSubsystem->OnLoopStateChanged.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoopStateChanged);
			LoopSubsystem->OnLoopStateChanged.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoopStateChanged);
			const FString MapName = InWorld.GetMapName();
			const ECampusLoopState InitialLoopState = LoopSubsystem->GetLoopState();
			CachePlayerStartFromWorld();
			if (MapName.Contains(TEXT("inclassroom")))
			{
				if (CampusShouldStartHallwayChase() && InitialLoopState != ECampusLoopState::Loop3_DreamBreak)
				{
					LoopSubsystem->SetLoopState(ECampusLoopState::Loop2_StealthChase);
					UGameplayStatics::OpenLevel(this, CampusLoop2HallwayLevelName);
					return;
				}

				if (CampusShouldSkipLoop1())
				{
					LoopSubsystem->SetLoopState(ECampusLoopState::Loop2_StealthChase);
					return;
				}

				if (InitialLoopState != ECampusLoopState::Loop1_Normal)
				{
					LoopSubsystem->ResetToFirstLoop();
					return;
				}

				if (TryShowStartMenu(LoopSubsystem))
				{
					return;
				}
			}
			else if (MapName.Contains(TEXT("zoulang")) && CampusShouldStartHallwayChase() && InitialLoopState != ECampusLoopState::Loop2_StealthChase)
			{
				LoopSubsystem->SetLoopState(ECampusLoopState::Loop2_StealthChase);
				return;
			}

			ApplyCurrentWorldState(LoopSubsystem->GetLoopState());
		}
	}
}

float UCampusLoop1RuntimeSubsystem::GetTeacherSuspicionRatio() const
{
	return FMath::Clamp(TeacherSuspicion, 0.0f, 1.0f);
}

bool UCampusLoop1RuntimeSubsystem::ShouldShowTeacherSuspicionUI() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	return LoopSubsystem && LoopSubsystem->IsInLoopState(ECampusLoopState::Loop2_StealthChase)
		&& !bHallwayEndingShown
		&& (TeacherSuspicion > CampusLoop2TeacherSuspicionFadeOutThreshold || bTeacherCurrentlySeesPlayer || bTeacherResetQueued);
}

bool UCampusLoop1RuntimeSubsystem::TryShowStartMenu(UCampusLoopStateSubsystem* LoopSubsystem)
{
	UWorld* World = GetWorld();
	APlayerController* PlayerController = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	if (!World || !PlayerController || !LoopSubsystem || LoopSubsystem->HasStartedGame())
	{
		return false;
	}

	if (StartMenuWidget)
	{
		StartMenuWidget->RemoveFromParent();
		StartMenuWidget = nullptr;
	}

	StartMenuWidget = CreateWidget<UCampusStartMenuWidget>(PlayerController, UCampusStartMenuWidget::StaticClass());
	if (!StartMenuWidget)
	{
		return false;
	}

	StartMenuWidget->OnStartGame.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleStartMenuStartGame);
	StartMenuWidget->OnStartGame.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleStartMenuStartGame);
	StartMenuWidget->BuildStartMenu();
	StartMenuWidget->AddToViewport(100);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(StartMenuWidget->TakeWidget());
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
	PlayerController->SetIgnoreMoveInput(true);
	PlayerController->SetIgnoreLookInput(true);
	return true;
}

void UCampusLoop1RuntimeSubsystem::HideStartMenuAndEnterGame()
{
	if (StartMenuWidget)
	{
		StartMenuWidget->RemoveFromParent();
		StartMenuWidget = nullptr;
	}

	if (UWorld* World = GetWorld())
	{
		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance->GetSubsystem<UCampusLoopStateSubsystem>())
			{
				LoopSubsystem->MarkGameStarted();
			}
		}
	}

	ApplyCurrentWorldState(ECampusLoopState::Loop1_Normal);
}

void UCampusLoop1RuntimeSubsystem::HandleStartMenuStartGame()
{
	HideStartMenuAndEnterGame();
}

void UCampusLoop1RuntimeSubsystem::StartExam()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0);
	if (!PlayerController)
	{
		return;
	}

	ApplyLoop1ExamTuningOverrides(World);

	APawn* Pawn = UGameplayStatics::GetPlayerPawn(World, 0);
	if (Pawn)
	{
		const FVector SeatedFootPoint = ResolveLoop1MarkerLocation(World, CampusLoop1ExamEntryMarkerName, CampusLoop1ExamEntryLocation);
		const FVector SeatedLocation = ResolveLoop1PawnLocationFromFootPoint(Pawn, SeatedFootPoint);
		const FVector DeskFocusLocation = ResolveLoop1MarkerLocation(World, CampusLoop1DeskLookMarkerName, CampusLoop1DeskFocus);
		const FRotator BodyRotation = CampusRuntimeLookAtYaw(SeatedLocation, DeskFocusLocation);
		const FRotator ViewRotation = CampusRuntimeLookAtView(SeatedLocation + FVector(0.0f, 0.0f, 50.0f), DeskFocusLocation);
		Pawn->SetActorEnableCollision(false);
		Pawn->SetActorLocation(SeatedLocation);
		Pawn->SetActorRotation(BodyRotation);
		if (ACampusHorrorPlayerCharacter* CampusCharacter = Cast<ACampusHorrorPlayerCharacter>(Pawn))
		{
			CampusCharacter->SetExamSeatedCamera(true);
		}
		if (AController* Controller = Pawn->GetController())
		{
			Controller->SetControlRotation(ViewRotation);
		}
		SetLoop1CameraView();
		UE_LOG(LogTemp, Log, TEXT("Campus Loop1 seated player at %s body=%s view=%s desk=%s."),
			*SeatedLocation.ToString(), *BodyRotation.ToString(), *ViewRotation.ToString(), *DeskFocusLocation.ToString());
	}

	DisableLoop1ExamEntryInteraction();

	if (ActiveWidget)
	{
		ActiveWidget->RemoveFromParent();
		ActiveWidget = nullptr;
	}

	ActiveWidget = CreateWidget<UCampusLoop1ExamWidget>(PlayerController, UCampusLoop1ExamWidget::StaticClass());
	if (!ActiveWidget)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("Campus Loop1 exam widget created."));
	ActiveWidget->OnExamCompleted.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleExamCompleted);
	ActiveWidget->OnExamFailed.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleExamFailed);
	ActiveWidget->AddToViewport(80);
	ActiveWidget->SetRetryMode(bLoop1ExamRetryPending);
	if (!bLoop1ExamRetryPending)
	{
		if (USoundBase* ExamStartBellSound = LoadExamBellSound(Loop1ExamStartBellSound, CampusLoop1ExamStartBellSoundPath, TEXT("exam start bell")))
		{
			UGameplayStatics::PlaySound2D(World, ExamStartBellSound);
		}
	}
	ActiveWidget->SetExamBellSounds(
		nullptr,
		LoadExamBellSound(Loop1ExamEndBellSound, CampusLoop1ExamEndBellSoundPath, TEXT("exam end bell")));
	ActiveWidget->SetWritingSound(LoadExamBellSound(Loop1ExamWritingSound, CampusLoop1ExamWritingSoundPath, TEXT("exam writing sound")));
	ActiveWidget->StartExam(CampusLoop1StepCount, CampusLoop1TimeLimitSeconds);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ActiveWidget->TakeWidget());
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
	PlayerController->SetIgnoreMoveInput(true);
	PlayerController->SetIgnoreLookInput(true);
}

void UCampusLoop1RuntimeSubsystem::HandleExamCompleted()
{
	bLoop1ExamRetryPending = false;
	DisableLoop1ExamEntryInteraction();

	if (ActiveWidget)
	{
		ActiveWidget->RemoveFromParent();
		ActiveWidget = nullptr;
	}

	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
		{
			PlayerController->SetIgnoreMoveInput(true);
			PlayerController->SetIgnoreLookInput(true);
			PlayerController->bShowMouseCursor = false;

			if (APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager)
			{
				CameraManager->StartCameraFade(0.0f, 1.0f, CampusLoop1ExamEyeCloseSeconds, FLinearColor::Black, false, true);
			}
		}

		World->GetTimerManager().ClearTimer(Loop1ExamTransitionTimerHandle);
		World->GetTimerManager().SetTimer(Loop1ExamTransitionTimerHandle, this, &UCampusLoop1RuntimeSubsystem::CompleteLoop1ExamTransition, CampusLoop1ExamEyeCloseSeconds, false);
	}
}

void UCampusLoop1RuntimeSubsystem::CompleteLoop1ExamTransition()
{
	if (UWorld* World = GetWorld())
	{
		PlacePlayerAtLoop2Spawn(World);

		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance->GetSubsystem<UCampusLoopStateSubsystem>())
			{
				LoopSubsystem->SetLoopState(ECampusLoopState::Loop2_StealthChase);
			}
		}

		RestoreGameInput();

		if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
		{
			if (APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager)
			{
				CameraManager->StartCameraFade(1.0f, 0.0f, CampusLoop1ExamEyeOpenSeconds, FLinearColor::Black, false, false);
			}
		}
	}
}

void UCampusLoop1RuntimeSubsystem::HandleExamFailed()
{
	bLoop1ExamRetryPending = true;
	if (ActiveWidget)
	{
		ActiveWidget->RemoveFromParent();
		ActiveWidget = nullptr;
	}

	StartExam();
}

void UCampusLoop1RuntimeSubsystem::HandleLoopStateChanged(ECampusLoopState OldState, ECampusLoopState NewState)
{
	(void)OldState;
	ApplyCurrentWorldState(NewState);
}

void UCampusLoop1RuntimeSubsystem::HandleLoop2CabinetOpened(AActor* InteractingActor)
{
	RefreshLoop2PlacedKeyAvailability();
	UE_LOG(LogTemp, Warning, TEXT("Campus Loop2 cabinet opened by=%s keyActor=%s keyInteractable=%s."),
		InteractingActor ? *InteractingActor->GetName() : TEXT("None"),
		Loop2PlacedKeyActor ? *Loop2PlacedKeyActor->GetName() : TEXT("None"),
		Loop2PlacedKeyInteractable ? TEXT("Valid") : TEXT("None"));
}

void UCampusLoop1RuntimeSubsystem::HandleLoop2PasswordNotePickedUp(AActor* Picker, FName ItemId)
{
	(void)Picker;
	if (ItemId != CampusLoop2PasswordNoteItemId)
	{
		return;
	}

	if (Loop2PasswordNoteActor)
	{
		Loop2PasswordNoteActor->SetActorHiddenInGame(true);
		Loop2PasswordNoteActor->SetActorEnableCollision(false);
	}
	if (Loop2PasswordNoteHintLight)
	{
		Loop2PasswordNoteHintLight->SetVisibility(false, true);
	}
	if (Loop2PasswordNoteInteractable)
	{
		Loop2PasswordNoteInteractable->bCanInteract = false;
		Loop2PasswordNoteInteractable->InteractionText = FText::GetEmpty();
	}
}

bool UCampusLoop1RuntimeSubsystem::ShouldRunInWorld(const UWorld& InWorld) const
{
	if (InWorld.WorldType != EWorldType::PIE && InWorld.WorldType != EWorldType::Game)
	{
		return false;
	}

	const FString MapName = InWorld.GetMapName();
	return MapName.Contains(TEXT("inclassroom")) || MapName.Contains(TEXT("zoulang"));
}

bool UCampusLoop1RuntimeSubsystem::IsHallwayTeacherThreatContext() const
{
	const UWorld* World = GetWorld();
	return CampusIsHallwayMap(World) && bHallwayTeacherTrapLatched;
}

bool UCampusLoop1RuntimeSubsystem::IsHallwayTeacherSeeingPlayer() const
{
	const UWorld* World = GetWorld();
	if (!IsHallwayTeacherThreatContext() || !LoopTeacherVisionDetector || !World)
	{
		return false;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	if (!PlayerPawn)
	{
		return false;
	}

	// Reuse the same vision detector path as classroom loop2 so crouch height,
	// body sample points, and desk/geometry occlusion all affect hallway stealth.
	return LoopTeacherVisionDetector->IsTargetVisible(PlayerPawn);
}

void UCampusLoop1RuntimeSubsystem::CachePlayerStartFromWorld()
{
	UWorld* World = GetWorld();
	APawn* Pawn = EnsureCampusPlayerCharacter(World);
	if (!Pawn)
	{
		return;
	}

	CachedPlayerStartLocation = Pawn->GetActorLocation();
	CachedPlayerStartRotation = Pawn->GetActorRotation();
	bHasCachedPlayerStart = true;
}

void UCampusLoop1RuntimeSubsystem::ApplyCurrentWorldState(ECampusLoopState LoopState)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	EnsureCampusPlayerCharacter(World);

	if (!bHasCachedPlayerStart)
	{
		CachePlayerStartFromWorld();
	}

	const FString MapName = World->GetMapName();
	if (MapName.Contains(TEXT("inclassroom")))
	{
		ApplyClassroomTraversalCollision();
		if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
		{
			if (ACampusHorrorHUD* CampusHUD = PlayerController->GetHUD<ACampusHorrorHUD>())
			{
				if (LoopState == ECampusLoopState::Loop1_Normal)
				{
					CampusHUD->SetGuideText(FText::FromString(TEXT("\u8003\u8bd5\u5373\u5c06\u5f00\u59cb \u8bf7\u8003\u751f\u5c3d\u5feb\u56de\u5230\u5ea7\u4f4d")), FLinearColor(1.0f, 0.92f, 0.58f, 1.0f), 5.0f, 1.2f);
				}
				else if (LoopState == ECampusLoopState::Loop2_StealthChase)
				{
					CampusHUD->ShowNarration(FText::FromString(TEXT("\u8bbe\u6cd5\u9003\u79bb\u8fd9\u4e2a\u6559\u5ba4")), 4.0f, FLinearColor(1.0f, 0.08f, 0.04f, 1.0f));
				}
				else
				{
					CampusHUD->ClearGuideText();
				}
			}
		}
		switch (LoopState)
		{
		case ECampusLoopState::Loop1_Normal:
			StopActiveChaser();
			DisableLoop2TeacherVision();
			StopLoop2EarringSound();
			StopLoop2Bgm();
			bLoop2BreakSoundPlayed = false;
			RestoreBaseLighting();
			ResetPlayerToLoopStart();
			RestoreGameInput();
			EnsureLoop1ExamEntryInteraction();
			EnsureLoop1TeacherIdle();
			break;
		case ECampusLoopState::Loop2_StealthChase:
			StopActiveChaser();
			DisableLoop1ExamEntryInteraction();
			ResetLoop2StealthPickupState();
			PlacePlayerAtLoop2Spawn(World);
			EnsureLoop2Actors();
			EnsureLoop2TeacherVision();
			ApplyLoop2LightingPreset();
			EnsureLoop2LampLights();
			PlayLoop2BreakSound();
			StartLoop2Bgm();
			RestoreGameInput();
			break;
		case ECampusLoopState::Loop3_DreamBreak:
			StopActiveChaser();
			DisableLoop1ExamEntryInteraction();
			DisableLoop2TeacherVision();
			StopLoop2EarringSound();
			StopLoop2Bgm();
			bLoop2BreakSoundPlayed = false;
			StopLoop2LampFlicker();
			ApplyLightingPreset(CampusLoop3LightColor, CampusLoop3LightIntensityMultiplier);
			RestoreGameInput();
			break;
		default:
			break;
		}
		return;
	}

	if (MapName.Contains(TEXT("zoulang")))
	{
		ClearHallwayEndingPopup();
		bHallwayEndingShown = false;
		if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
		{
			if (ACampusHorrorHUD* CampusHUD = PlayerController->GetHUD<ACampusHorrorHUD>())
			{
				if (LoopState == ECampusLoopState::Loop2_StealthChase)
				{
					CampusHUD->ShowNarration(FText::FromString(TEXT("\u8dd1")), 3.0f, FLinearColor(1.0f, 0.08f, 0.04f, 1.0f), 2.4f);
				}
				else
				{
					CampusHUD->ClearGuideText();
				}
			}
		}
		switch (LoopState)
		{
		case ECampusLoopState::Loop1_Normal:
			StopActiveChaser();
			StopLoop2EarringSound();
			StopLoop2Bgm();
			bLoop2BreakSoundPlayed = false;
			RestoreBaseLighting();
			EnsureHallwayPreviewTeacher();
			RestoreGameInput();
			break;
		case ECampusLoopState::Loop2_StealthChase:
			DisableLoop2TeacherVision();
			StopLoop2EarringSound();
			if (CampusShouldPlayLoop2HallwayBgm())
			{
				StartLoop2HallwayBgm();
			}
			else
			{
				StopLoop2Bgm();
			}
			ApplyLoop2LightingPreset();
			StopLoop2LampFlicker();
			EnsureHallwayPreviewTeacher();
			EnsureHallwayExitZone();
			StartHallwayEscape();
			RestoreGameInput();
			break;
		case ECampusLoopState::Loop3_DreamBreak:
			StopActiveChaser();
			DisableLoop2TeacherVision();
			StopLoop2EarringSound();
			StopLoop2Bgm();
			bLoop2BreakSoundPlayed = false;
			StopLoop2LampFlicker();
			ApplyLightingPreset(CampusLoop3LightColor, CampusLoop3LightIntensityMultiplier);
			RestoreGameInput();
			break;
		default:
			break;
		}
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop1ExamEntryInteraction()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UGameInstance* GameInstance = World->GetGameInstance();
	UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	if (!LoopSubsystem || !LoopSubsystem->IsInLoopState(ECampusLoopState::Loop1_Normal))
	{
		return;
	}

	if (!Loop1ExamEntryActor)
	{
		Loop1ExamEntryActor = FindActorByName(World, CampusLoop1ExamEntryActorName);
	}

	if (!Loop1ExamEntryActor)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Name = FName(CampusLoop1ExamEntryActorName);
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Loop1ExamEntryActor = World->SpawnActor<AActor>(AActor::StaticClass(), ResolveLoop1MarkerLocation(World, CampusLoop1ExamEntryMarkerName, CampusLoop1ExamEntryLocation), FRotator::ZeroRotator, SpawnParameters);
	}

	if (!Loop1ExamEntryActor)
	{
		return;
	}

	UBoxComponent* InteractionBox = Loop1ExamEntryActor->FindComponentByClass<UBoxComponent>();
	if (!InteractionBox)
	{
		InteractionBox = NewObject<UBoxComponent>(Loop1ExamEntryActor, TEXT("Loop1ExamEntryBox"));
		if (InteractionBox)
		{
			InteractionBox->RegisterComponent();
			Loop1ExamEntryActor->AddInstanceComponent(InteractionBox);
			Loop1ExamEntryActor->SetRootComponent(InteractionBox);
		}
	}

	if (InteractionBox)
	{
		InteractionBox->SetMobility(EComponentMobility::Movable);
		InteractionBox->SetBoxExtent(FVector(55.0f, 45.0f, 70.0f));
		InteractionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		InteractionBox->SetCollisionObjectType(ECC_WorldDynamic);
		InteractionBox->SetCollisionResponseToAllChannels(ECR_Ignore);
		InteractionBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		InteractionBox->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
		InteractionBox->SetHiddenInGame(true);
	}

	const FVector EntryLocation = ResolveLoop1MarkerLocation(World, CampusLoop1ExamEntryMarkerName, CampusLoop1ExamEntryLocation);
	Loop1ExamEntryActor->SetActorLocation(EntryLocation, false, nullptr, ETeleportType::TeleportPhysics);
	Loop1ExamEntryActor->SetActorHiddenInGame(true);
	Loop1ExamEntryActor->SetActorEnableCollision(true);
	Loop1ExamEntryActor->Tags.AddUnique(FName(CampusLoop1ExamEntryActorName));

	Loop1ExamEntryInteractable = Loop1ExamEntryActor->FindComponentByClass<UCampusInteractableComponent>();
	if (!Loop1ExamEntryInteractable)
	{
		Loop1ExamEntryInteractable = NewObject<UCampusInteractableComponent>(Loop1ExamEntryActor, TEXT("Loop1ExamEntryInteractable"));
		if (Loop1ExamEntryInteractable)
		{
			Loop1ExamEntryInteractable->RegisterComponent();
			Loop1ExamEntryActor->AddInstanceComponent(Loop1ExamEntryInteractable);
		}
	}

	if (Loop1ExamEntryInteractable)
	{
		Loop1ExamEntryInteractable->OnInteracted.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoop1ExamEntryInteracted);
		Loop1ExamEntryInteractable->OnInteracted.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoop1ExamEntryInteracted);
		Loop1ExamEntryInteractable->InteractionText = NSLOCTEXT("CampusHorror", "Loop1ExamEntryInteractionText", "开始考试");
		Loop1ExamEntryInteractable->bCanInteract = ActiveWidget == nullptr;
		Loop1ExamEntryInteractable->bRestrictToLoopState = true;
		Loop1ExamEntryInteractable->RequiredLoopState = ECampusLoopState::Loop1_Normal;
	}
}

void UCampusLoop1RuntimeSubsystem::DisableLoop1ExamEntryInteraction()
{
	if (Loop1ExamEntryInteractable)
	{
		Loop1ExamEntryInteractable->bCanInteract = false;
		Loop1ExamEntryInteractable->InteractionText = FText::GetEmpty();
	}

	if (Loop1ExamEntryActor)
	{
		Loop1ExamEntryActor->SetActorEnableCollision(false);
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop1TeacherIdle()
{
	LoopTeacherActor = EnsureLoop2TeacherActor();
	if (!LoopTeacherActor)
	{
		return;
	}

	LoopTeacherActor->SetActorHiddenInGame(false);
	LoopTeacherActor->SetActorEnableCollision(true);
	LoopTeacherActor->SetActorLocationAndRotation(CampusLoop2TeacherRootLocationFromFootPoint(CampusLoop2TeacherLocation), CampusLoop2TeacherInitialRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	LoopTeacherActor->SetActorScale3D(CampusLoop2TeacherScale);

	if (LoopTeacherVisionDetector)
	{
		LoopTeacherVisionDetector->StopDetection();
	}
	if (LoopTeacherVisionBeam)
	{
		LoopTeacherVisionBeam->SetVisibility(false, true);
	}
	if (UProceduralMeshComponent* VisionConeComponent = CampusFindLoop2TeacherVisionConeComponent(LoopTeacherActor))
	{
		VisionConeComponent->SetVisibility(false, true);
	}
	if (USkeletalMeshComponent* MeshComponent = LoopTeacherActor->FindComponentByClass<USkeletalMeshComponent>())
	{
		if (UAnimSequence* IdleAnimation = LoadObject<UAnimSequence>(nullptr, CampusLoop2TeacherLookAroundAnimPath))
		{
			MeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			MeshComponent->PlayAnimation(IdleAnimation, true);
			MeshComponent->SetPlayRate(1.0f);
		}
	}

	bLoop2TeacherVisionActive = false;
	bTeacherCurrentlySeesPlayer = false;
	bTeacherResetQueued = false;
	ResetTeacherSuspicionState();
}

void UCampusLoop1RuntimeSubsystem::ShowHallwayEndingPopup()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0);
	if (!PlayerController)
	{
		return;
	}

	if (EndingPopupWidget)
	{
		EndingPopupWidget->RemoveFromParent();
		EndingPopupWidget = nullptr;
	}

	EndingPopupWidget = CreateWidget<UCampusEndingPopupWidget>(PlayerController, UCampusEndingPopupWidget::StaticClass());
	if (!EndingPopupWidget)
	{
		return;
	}

	EndingPopupWidget->SetEndingText(
		FText::FromString(TEXT("\u606d\u559c\u9003\u79bb\u5669\u68a6")),
		FText::FromString(TEXT("\u4f60\u6210\u529f\u9003\u79bb\u4e86\u8d70\u5eca\u8ffd\u9010\uff0c\u987a\u5229\u79bb\u5f00\u4e86\u8fd9\u573a\u8003\u8bd5\u5669\u68a6\u3002")));
	EndingPopupWidget->AddToViewport(120);
}

void UCampusLoop1RuntimeSubsystem::ClearHallwayEndingPopup()
{
	if (EndingPopupWidget)
	{
		EndingPopupWidget->RemoveFromParent();
		EndingPopupWidget = nullptr;
	}
}

void UCampusLoop1RuntimeSubsystem::HandleHallwayExitInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable)
{
	(void)InteractingActor;
	(void)Interactable;
	CompleteHallwayEscape();
}

void UCampusLoop1RuntimeSubsystem::CompleteHallwayEscape()
{
	UWorld* World = GetWorld();
	if (!World || !CampusIsHallwayMap(World) || bHallwayEndingShown)
	{
		return;
	}

	bHallwayEndingShown = true;
	World->GetTimerManager().ClearTimer(TeacherResetTimerHandle);
	bTeacherResetQueued = false;
	bTeacherCurrentlySeesPlayer = false;
	ResetTeacherSuspicionState();

	StopActiveChaser();
	DisableLoop2TeacherVision();
	StopLoop2EarringSound();
	StopLoop2Bgm();
	bLoop2BreakSoundPlayed = false;

	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
	{
		if (ACampusHorrorHUD* CampusHUD = PlayerController->GetHUD<ACampusHorrorHUD>())
		{
			CampusHUD->HideNarration();
		}

		PlayerController->SetPause(true);
		PlayerController->SetIgnoreMoveInput(true);
		PlayerController->SetIgnoreLookInput(true);
		PlayerController->bShowMouseCursor = true;

		FInputModeUIOnly InputMode;
		PlayerController->SetInputMode(InputMode);
	}

	ShowHallwayEndingPopup();
}

void UCampusLoop1RuntimeSubsystem::HandleLoop1ExamEntryInteracted(AActor* InteractingActor, UCampusInteractableComponent* Interactable)
{
	(void)InteractingActor;
	(void)Interactable;

	if (ActiveWidget)
	{
		return;
	}

	StartExam();
}

void UCampusLoop1RuntimeSubsystem::ResetPlayerToLoopStart() const
{
	UWorld* World = GetWorld();
	APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!Pawn)
	{
		return;
	}

	const FVector TargetFootPoint = ResolveLoop1MarkerLocation(World, CampusLoop1SpawnMarkerName, CampusLoop1StartLocation);
	const FVector TargetLocation = ResolveLoop1PawnLocationFromFootPoint(Pawn, TargetFootPoint);
	const FVector DeskFocusLocation = ResolveLoop1MarkerLocation(World, CampusLoop1DeskLookMarkerName, CampusLoop1DeskFocus);
	const FRotator BodyRotation = CampusRuntimeLookAtYaw(TargetLocation, DeskFocusLocation);
	const FRotator ViewRotation = CampusRuntimeLookAtView(TargetLocation + FVector(0.0f, 0.0f, 50.0f), DeskFocusLocation);
	Pawn->SetActorEnableCollision(true);
	Pawn->SetActorLocation(TargetLocation);
	Pawn->SetActorRotation(BodyRotation);
	if (ACampusHorrorPlayerCharacter* CampusCharacter = Cast<ACampusHorrorPlayerCharacter>(Pawn))
	{
		CampusCharacter->SetExamSeatedCamera(false);
	}
	if (AController* Controller = Pawn->GetController())
	{
		Controller->SetControlRotation(ViewRotation);
	}
}

void UCampusLoop1RuntimeSubsystem::ResetPlayerFromTeacherVision()
{
	if (CampusIsHallwayMap(GetWorld()) && bHallwayEndingShown)
	{
		bTeacherResetQueued = false;
		bTeacherCurrentlySeesPlayer = false;
		ResetTeacherSuspicionState();
		return;
	}

	LogLoop2TeacherState(TEXT("reset-before"));
	bTeacherResetQueued = false;
	bTeacherCurrentlySeesPlayer = false;
	ResetTeacherSuspicionState();
	FadeOutLoop2EarringSound(CampusLoop2EarringResetFadeOutSeconds);
	UpdateLoop2BgmLayer2();
	ResetLoop2StealthPickupState();

	UWorld* World = GetWorld();
	APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!World || !Pawn)
	{
		return;
	}

	if (IsHallwayTeacherThreatContext())
	{
		RestartHallwayStealthChase();
		return;
	}

	PlacePlayerAtLoop2Spawn(World);

	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
	{
		if (APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager)
		{
			CameraManager->StartCameraFade(0.85f, 0.0f, 0.35f, CampusLoop2DangerLightColor, false, false);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::ResetLoop2StealthPickupState()
{
	UWorld* World = GetWorld();
	APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (UCampusInventoryComponent* Inventory = Pawn ? Pawn->FindComponentByClass<UCampusInventoryComponent>() : nullptr)
	{
		while (Inventory->RemoveItem(CampusLoop2PasswordNoteItemId))
		{
		}
		while (Inventory->RemoveItem(CampusLoop2ClassroomKeyItemId))
		{
		}
	}

	if (!Loop2CabinetDoorActor)
	{
		Loop2CabinetDoorActor = FindLoop2CabinetDoorActor();
	}
	if (Loop2CabinetDoorActor)
	{
		TArray<USceneComponent*> DoorSceneComponents;
		Loop2CabinetDoorActor->GetComponents<USceneComponent>(DoorSceneComponents);
		for (USceneComponent* SceneComponent : DoorSceneComponents)
		{
			if (SceneComponent)
			{
				SceneComponent->SetMobility(EComponentMobility::Movable);
			}
		}

		Loop2CabinetDoorComponent = Loop2CabinetDoorActor->FindComponentByClass<UCampusDoorComponent>();
		if (Loop2CabinetDoorComponent)
		{
			Loop2CabinetDoorComponent->SetOpen(false);
			Loop2CabinetDoorComponent->SetComponentTickEnabled(false);
		}
		Loop2CabinetDoorActor->SetActorLocationAndRotation(CampusLoop2CabinetDoorClosedLocation, CampusLoop2CabinetDoorClosedRotation, false, nullptr, ETeleportType::TeleportPhysics);
		Loop2CabinetDoorActor->SetActorHiddenInGame(false);
		Loop2CabinetDoorActor->SetActorEnableCollision(true);
	}

	Loop2PasswordNoteActor = nullptr;
	Loop2PasswordNoteInteractable = nullptr;
	Loop2PasswordNotePickup = nullptr;
	EnsureLoop2PasswordNoteInteraction();
	if (bHasLoop2PasswordNoteInitialTransform && Loop2PasswordNoteActor)
	{
		Loop2PasswordNoteActor->SetActorTransform(Loop2PasswordNoteInitialTransform, false, nullptr, ETeleportType::TeleportPhysics);
		Loop2PasswordNoteActor->SetActorHiddenInGame(false);
		Loop2PasswordNoteActor->SetActorEnableCollision(true);
	}
	if (Loop2PasswordNotePickup)
	{
		Loop2PasswordNotePickup->CancelPickup();
	}

	Loop2PlacedKeyActor = nullptr;
	Loop2PlacedKeyInteractable = nullptr;
	Loop2PlacedKeyPickup = nullptr;
	EnsureLoop2PlacedKeyInteraction();
	if (bHasLoop2PlacedKeyInitialTransform && Loop2PlacedKeyActor)
	{
		Loop2PlacedKeyActor->SetActorTransform(Loop2PlacedKeyInitialTransform, false, nullptr, ETeleportType::TeleportPhysics);
		Loop2PlacedKeyActor->SetActorHiddenInGame(false);
		Loop2PlacedKeyActor->SetActorEnableCollision(true);
	}
	if (Loop2PlacedKeyPickup)
	{
		Loop2PlacedKeyPickup->CancelPickup();
	}
	if (Loop2PlacedKeyInteractable)
	{
		Loop2PlacedKeyInteractable->InteractionText = NSLOCTEXT("CampusHorror", "PlacedKeyPickupInteractionText", "拾取钥匙");
		Loop2PlacedKeyInteractable->bCanInteract = false;
	}

	EnsureLoop2CabinetInteraction();
	RefreshLoop2PlacedKeyAvailability();
}

void UCampusLoop1RuntimeSubsystem::StopActiveChaser()
{
	if (ActiveChaser)
	{
		ActiveChaser->Destroy();
		ActiveChaser = nullptr;
	}
}

void UCampusLoop1RuntimeSubsystem::SetLoop1CameraView() const
{
	UWorld* World = GetWorld();
	APlayerController* PlayerController = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	if (!PlayerController)
	{
		return;
	}

	if (AActor* CameraActor = FindActorByName(World, CampusLoop1OverheadCameraName))
	{
		PlayerController->SetViewTargetWithBlend(CameraActor, 0.15f);
	}
}

void UCampusLoop1RuntimeSubsystem::RestorePlayerCameraView() const
{
	UWorld* World = GetWorld();
	APlayerController* PlayerController = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!PlayerController || !Pawn)
	{
		return;
	}

	PlayerController->SetViewTargetWithBlend(Pawn, 0.15f);
}

void UCampusLoop1RuntimeSubsystem::CacheLightState(ULightComponent* LightComponent)
{
	if (!LightComponent)
	{
		return;
	}

	const TWeakObjectPtr<ULightComponent> LightKey(LightComponent);
	if (CachedLightStates.Contains(LightKey))
	{
		return;
	}

	FCampusCachedLightState& CachedState = CachedLightStates.Add(LightKey);
	CachedState.LightColor = LightComponent->GetLightColor();
	CachedState.Intensity = LightComponent->Intensity;
	CachedState.Mobility = LightComponent->Mobility;
}

void UCampusLoop1RuntimeSubsystem::CacheSkyLightState(USkyLightComponent* SkyLightComponent)
{
	if (!SkyLightComponent)
	{
		return;
	}

	const TWeakObjectPtr<USkyLightComponent> SkyLightKey(SkyLightComponent);
	if (CachedSkyLightStates.Contains(SkyLightKey))
	{
		return;
	}

	FCampusCachedSkyLightState& CachedState = CachedSkyLightStates.Add(SkyLightKey);
	CachedState.LightColor = SkyLightComponent->GetLightColor();
	CachedState.Intensity = SkyLightComponent->Intensity;
	CachedState.Mobility = SkyLightComponent->Mobility;
}

void UCampusLoop1RuntimeSubsystem::RestoreBaseLighting()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (Loop2VisionFog)
	{
		Loop2VisionFog->Destroy();
		Loop2VisionFog = nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		TArray<USkyLightComponent*> SkyLightComponents;
		Actor->GetComponents<USkyLightComponent>(SkyLightComponents);
		for (USkyLightComponent* SkyLightComponent : SkyLightComponents)
		{
			if (!SkyLightComponent)
			{
				continue;
			}

			CacheSkyLightState(SkyLightComponent);
			const TWeakObjectPtr<USkyLightComponent> SkyLightKey(SkyLightComponent);
			const FCampusCachedSkyLightState* CachedState = CachedSkyLightStates.Find(SkyLightKey);
			if (!CachedState)
			{
				continue;
			}

			SkyLightComponent->SetMobility(CachedState->Mobility);
			SkyLightComponent->SetLightColor(CachedState->LightColor);
			SkyLightComponent->SetIntensity(CachedState->Intensity);
		}

		TArray<ULightComponent*> LightComponents;
		Actor->GetComponents<ULightComponent>(LightComponents);
		for (ULightComponent* LightComponent : LightComponents)
		{
			if (!LightComponent)
			{
				continue;
			}

			CacheLightState(LightComponent);
			const TWeakObjectPtr<ULightComponent> LightKey(LightComponent);
			const FCampusCachedLightState* CachedState = CachedLightStates.Find(LightKey);
			if (!CachedState)
			{
				continue;
			}

			LightComponent->SetMobility(CachedState->Mobility);
			LightComponent->SetLightColor(CachedState->LightColor);
			LightComponent->SetIntensity(CachedState->Intensity);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::ApplyLightingPreset(const FLinearColor& LightColor, float IntensityMultiplier)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		TArray<ULightComponent*> LightComponents;
		Actor->GetComponents<ULightComponent>(LightComponents);
		for (ULightComponent* LightComponent : LightComponents)
		{
			if (!LightComponent)
			{
				continue;
			}

			CacheLightState(LightComponent);
			const TWeakObjectPtr<ULightComponent> LightKey(LightComponent);
			const FCampusCachedLightState* CachedState = CachedLightStates.Find(LightKey);
			if (!CachedState)
			{
				continue;
			}

			LightComponent->SetMobility(EComponentMobility::Movable);
			const FLinearColor GradedLightColor = CachedState->LightColor * 0.55f + LightColor * 0.45f;
			LightComponent->SetLightColor(GradedLightColor);
			LightComponent->SetIntensity(CachedState->Intensity * IntensityMultiplier);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::ApplyLoop2LightingPreset()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		TArray<USkyLightComponent*> SkyLightComponents;
		Actor->GetComponents<USkyLightComponent>(SkyLightComponents);
		for (USkyLightComponent* SkyLightComponent : SkyLightComponents)
		{
			if (!SkyLightComponent)
			{
				continue;
			}

			CacheSkyLightState(SkyLightComponent);
			const TWeakObjectPtr<USkyLightComponent> SkyLightKey(SkyLightComponent);
			const FCampusCachedSkyLightState* CachedState = CachedSkyLightStates.Find(SkyLightKey);
			if (!CachedState)
			{
				continue;
			}

			SkyLightComponent->SetMobility(EComponentMobility::Movable);
			SkyLightComponent->SetLightColor(CampusLoop2AmbientColor);
			SkyLightComponent->SetIntensity(CachedState->Intensity * 0.32f);
		}

		TArray<ULightComponent*> LightComponents;
		Actor->GetComponents<ULightComponent>(LightComponents);
		for (ULightComponent* LightComponent : LightComponents)
		{
			if (!LightComponent || LightComponent == LoopTeacherVisionBeam)
			{
				continue;
			}

			CacheLightState(LightComponent);
			const TWeakObjectPtr<ULightComponent> LightKey(LightComponent);
			const FCampusCachedLightState* CachedState = CachedLightStates.Find(LightKey);
			if (!CachedState)
			{
				continue;
			}

			LightComponent->SetMobility(EComponentMobility::Movable);
			if (Cast<UDirectionalLightComponent>(LightComponent))
			{
				const FLinearColor RedKeyLight = CachedState->LightColor * 0.15f + CampusLoop2LightColor * 0.85f;
				LightComponent->SetLightColor(RedKeyLight);
				LightComponent->SetIntensity(CachedState->Intensity * 0.42f);
			}
			else if (Cast<USpotLightComponent>(LightComponent))
			{
				const FLinearColor PracticalColor = CachedState->LightColor * 0.20f + CampusLoop2PracticalLightColor * 0.80f;
				LightComponent->SetLightColor(PracticalColor);
				LightComponent->SetIntensity(CachedState->Intensity * 0.68f);
			}
			else if (Cast<UPointLightComponent>(LightComponent))
			{
				const FLinearColor PracticalColor = CachedState->LightColor * 0.20f + CampusLoop2LightColor * 0.80f;
				LightComponent->SetLightColor(PracticalColor);
				LightComponent->SetIntensity(CachedState->Intensity * 0.50f);
			}
			else
			{
				const FLinearColor GradedLightColor = CachedState->LightColor * 0.25f + CampusLoop2LightColor * 0.75f;
				LightComponent->SetLightColor(GradedLightColor);
				LightComponent->SetIntensity(CachedState->Intensity * CampusLoop2LightIntensityMultiplier);
			}
		}
	}

	EnsureLoop2VisionFog();
}

bool UCampusLoop1RuntimeSubsystem::ShouldKeepLoop2Light(const ULightComponent* LightComponent) const
{
	if (!LightComponent)
	{
		return false;
	}

	return LightComponent == LoopTeacherVisionBeam
		|| LightComponent == Loop2CabinetHintLight
		|| LightComponent == Loop2PasswordNoteHintLight
		|| LightComponent->GetFName() == CampusLoop2LampLightComponentName;
}

void UCampusLoop1RuntimeSubsystem::SuppressLoop2BackgroundLighting()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		TArray<USkyLightComponent*> SkyLightComponents;
		Actor->GetComponents<USkyLightComponent>(SkyLightComponents);
		for (USkyLightComponent* SkyLightComponent : SkyLightComponents)
		{
			if (!SkyLightComponent)
			{
				continue;
			}

			CacheSkyLightState(SkyLightComponent);
			SkyLightComponent->SetMobility(EComponentMobility::Movable);
			SkyLightComponent->SetIntensity(0.2f);
		}

		TArray<ULightComponent*> LightComponents;
		Actor->GetComponents<ULightComponent>(LightComponents);
		for (ULightComponent* LightComponent : LightComponents)
		{
			if (!LightComponent || ShouldKeepLoop2Light(LightComponent))
			{
				continue;
			}

			CacheLightState(LightComponent);
			LightComponent->SetMobility(EComponentMobility::Movable);
			LightComponent->SetIntensity(0.0f);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2LampLights()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	Loop2LampLights.RemoveAll([](const FCampusLoop2LampLight& LampLight)
	{
		return !LampLight.LampActor.IsValid() || !LampLight.LightComponent.IsValid();
	});

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	const TArray<FString> LampTokens = { FString(TEXT("Lamp")) };
	if (!Loop2LampOffMesh)
	{
		Loop2LampOffMesh = LoadObject<UStaticMesh>(nullptr, CampusLoop2LampOffMeshPath);
		if (!Loop2LampOffMesh)
		{
			UE_LOG(LogTemp, Warning, TEXT("Campus Loop2 failed to load lamp off mesh: %s."), CampusLoop2LampOffMeshPath);
		}
	}

	int32 AddedCount = 0;
	for (AActor* Actor : AllActors)
	{
		if (!CampusActorMatchesAnyToken(Actor, LampTokens))
		{
			continue;
		}

		if (Loop2LampLights.ContainsByPredicate([Actor](const FCampusLoop2LampLight& LampLight)
		{
			return LampLight.LampActor.Get() == Actor;
		}))
		{
			continue;
		}

		UStaticMeshComponent* LampMeshComponent = Actor->FindComponentByClass<UStaticMeshComponent>();
		const FVector LightLocation = (LampMeshComponent ? LampMeshComponent->Bounds.Origin : Actor->GetActorLocation()) + FVector(0.0f, 0.0f, CampusLoop2LampLightVerticalOffset);

		USpotLightComponent* LampLightComponent = nullptr;
		TArray<USpotLightComponent*> SpotLightComponents;
		Actor->GetComponents<USpotLightComponent>(SpotLightComponents);
		for (USpotLightComponent* ExistingSpotLight : SpotLightComponents)
		{
			if (ExistingSpotLight && ExistingSpotLight->GetFName() == CampusLoop2LampLightComponentName)
			{
				LampLightComponent = ExistingSpotLight;
				break;
			}
		}

		if (!LampLightComponent)
		{
			LampLightComponent = NewObject<USpotLightComponent>(Actor, CampusLoop2LampLightComponentName);
			if (!LampLightComponent)
			{
				continue;
			}

			LampLightComponent->SetMobility(EComponentMobility::Movable);
			LampLightComponent->SetupAttachment(Actor->GetRootComponent());
			LampLightComponent->SetIntensity(CampusLoop2LampLightIntensity);
			LampLightComponent->SetAttenuationRadius(CampusLoop2LampLightRadius);
			LampLightComponent->SetInnerConeAngle(CampusLoop2LampSpotInnerAngle);
			LampLightComponent->SetOuterConeAngle(CampusLoop2LampSpotOuterAngle);
			LampLightComponent->SetCastShadows(false);
			LampLightComponent->RegisterComponent();
			Actor->AddInstanceComponent(LampLightComponent);
			++AddedCount;
		}

		LampLightComponent->SetWorldLocationAndRotation(LightLocation, FRotator(-90.0f, 0.0f, 0.0f));
		LampLightComponent->SetVisibility(true, true);

		FCampusLoop2LampLight LampLight;
		LampLight.LampActor = Actor;
		LampLight.LampMeshComponent = LampMeshComponent;
		LampLight.OriginalMesh = LampMeshComponent ? LampMeshComponent->GetStaticMesh() : nullptr;
		if (LampMeshComponent)
		{
			LampLight.OriginalMeshMobility = LampMeshComponent->Mobility;
			LampLight.OriginalMeshRelativeLocation = LampMeshComponent->GetRelativeLocation();
			LampLight.OriginalMeshRelativeRotation = LampMeshComponent->GetRelativeRotation();
			LampLight.OriginalMeshRelativeScale = LampMeshComponent->GetRelativeScale3D();
			LampLight.OriginalMeshBoundsOrigin = LampMeshComponent->Bounds.Origin;
		}
		LampLight.LightComponent = LampLightComponent;
		LampLight.BaseIntensity = CampusLoop2LampLightIntensity;
		const int32 LampIndex = Loop2LampLights.Num();
		LampLight.Frequency = 1.15f + static_cast<float>((LampIndex * 37) % 9) * 0.21f;
		LampLight.Phase = static_cast<float>((LampIndex * 53) % 17) * 0.37f;
		LampLight.bDangerRed = LampIndex == 1 || LampIndex == 4;
		if (LampMeshComponent && LampMeshComponent->Mobility != EComponentMobility::Movable)
		{
			LampMeshComponent->SetMobility(EComponentMobility::Movable);
		}
		LampLightComponent->SetLightColor(LampLight.bDangerRed ? CampusLoop2LampDangerRedColor : CampusLoop2LampLightColor);
		Loop2LampLights.Add(LampLight);
	}

	SuppressLoop2BackgroundLighting();

	if (Loop2LampLights.Num() > 0)
	{
		World->GetTimerManager().SetTimer(Loop2LampFlickerTimerHandle, this, &UCampusLoop1RuntimeSubsystem::UpdateLoop2LampFlicker, CampusLoop2LampFlickerInterval, true);
		UpdateLoop2LampFlicker();
	}

	UE_LOG(LogTemp, Log, TEXT("Campus Loop2 lamp lights active count=%d added=%d."), Loop2LampLights.Num(), AddedCount);
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2LampFlicker()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float TimeSeconds = World->GetTimeSeconds();
	for (FCampusLoop2LampLight& LampLight : Loop2LampLights)
	{
		USpotLightComponent* LightComponent = LampLight.LightComponent.Get();
		if (!LightComponent)
		{
			continue;
		}

		const float T = TimeSeconds * LampLight.Frequency + LampLight.Phase;
		const float WarmPulse = 0.5f + 0.5f * FMath::Sin(T * TWO_PI);
		const float NeedlePulse = 0.5f + 0.5f * FMath::Sin((T * 2.73f + LampLight.Phase) * TWO_PI);
		const float DropWindow = FMath::Frac(T * 0.67f);
		const float DropScale = DropWindow < 0.20f ? 0.0f : 1.0f;
		const float IntensityScale = FMath::Clamp((0.44f + WarmPulse * 0.46f + NeedlePulse * 0.20f) * DropScale, CampusLoop2LampFlickerMinScale, CampusLoop2LampFlickerMaxScale);
		LightComponent->SetIntensity(LampLight.BaseIntensity * IntensityScale);

		UStaticMeshComponent* LampMeshComponent = LampLight.LampMeshComponent.Get();
		UStaticMesh* OriginalMesh = LampLight.OriginalMesh.Get();
		if (LampMeshComponent && Loop2LampOffMesh && OriginalMesh)
		{
			const bool bShouldUseOffMesh = IntensityScale <= KINDA_SMALL_NUMBER;
			if (bShouldUseOffMesh != LampLight.bUsingOffMesh)
			{
				LampMeshComponent->SetStaticMesh(bShouldUseOffMesh ? Loop2LampOffMesh.Get() : OriginalMesh);
				LampMeshComponent->SetRelativeLocation(LampLight.OriginalMeshRelativeLocation);
				LampMeshComponent->SetRelativeRotation(bShouldUseOffMesh ? CampusLoop2LampOffMeshRelativeRotation(LampMeshComponent->GetComponentLocation()) : LampLight.OriginalMeshRelativeRotation);
				LampMeshComponent->SetRelativeScale3D(bShouldUseOffMesh ? CampusLoop2LampOffMeshRelativeScale : LampLight.OriginalMeshRelativeScale);
				if (bShouldUseOffMesh)
				{
					const float VerticalBoundsDelta = LampLight.OriginalMeshBoundsOrigin.Z - LampMeshComponent->Bounds.Origin.Z;
					LampMeshComponent->AddWorldOffset(FVector(0.0f, 0.0f, VerticalBoundsDelta), false, nullptr, ETeleportType::TeleportPhysics);
				}
				LampLight.bUsingOffMesh = bShouldUseOffMesh;
				if (bShouldUseOffMesh && TimeSeconds - LampLight.LastFlashSoundTime >= CampusLoop2LampFlashMinInterval && FMath::FRand() <= CampusLoop2LampFlashChance)
				{
					if (!Loop2LampFlashSound)
					{
						Loop2LampFlashSound = LoadObject<USoundBase>(nullptr, CampusLoop2LampFlashSoundPath);
						if (!Loop2LampFlashSound)
						{
							UE_LOG(LogTemp, Warning, TEXT("Campus Loop2 failed to load lamp flash sound: %s."), CampusLoop2LampFlashSoundPath);
						}
					}

					if (Loop2LampFlashSound)
					{
						const float PitchMultiplier = FMath::FRandRange(0.92f, 1.08f);
						UGameplayStatics::PlaySoundAtLocation(World, Loop2LampFlashSound, LampMeshComponent->GetComponentLocation(), CampusLoop2LampFlashVolume, PitchMultiplier);
						LampLight.LastFlashSoundTime = TimeSeconds;
					}
				}
			}
		}
	}
}

void UCampusLoop1RuntimeSubsystem::StopLoop2LampFlicker()
{
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(Loop2LampFlickerTimerHandle);
	}

	for (FCampusLoop2LampLight& LampLight : Loop2LampLights)
	{
		if (UStaticMeshComponent* LampMeshComponent = LampLight.LampMeshComponent.Get())
		{
			if (UStaticMesh* OriginalMesh = LampLight.OriginalMesh.Get())
			{
				LampMeshComponent->SetStaticMesh(OriginalMesh);
			}
			LampMeshComponent->SetRelativeLocation(LampLight.OriginalMeshRelativeLocation);
			LampMeshComponent->SetRelativeRotation(LampLight.OriginalMeshRelativeRotation);
			LampMeshComponent->SetRelativeScale3D(LampLight.OriginalMeshRelativeScale);
			LampMeshComponent->SetMobility(LampLight.OriginalMeshMobility);
		}

		if (USpotLightComponent* LightComponent = LampLight.LightComponent.Get())
		{
			LightComponent->DestroyComponent();
		}
	}
	Loop2LampLights.Reset();
}

void UCampusLoop1RuntimeSubsystem::PlayLoop2BreakSound()
{
	if (bLoop2BreakSoundPlayed)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!Loop2BreakSound)
	{
		Loop2BreakSound = LoadObject<USoundBase>(nullptr, CampusLoop2BreakSoundPath);
		if (!Loop2BreakSound)
		{
			UE_LOG(LogTemp, Warning, TEXT("Campus Loop2 failed to load break sound: %s."), CampusLoop2BreakSoundPath);
			return;
		}
	}

	UGameplayStatics::PlaySound2D(World, Loop2BreakSound);
	bLoop2BreakSoundPlayed = true;
}

USoundBase* UCampusLoop1RuntimeSubsystem::LoadExamBellSound(TObjectPtr<USoundBase>& CachedSound, const TCHAR* SoundPath, const TCHAR* LogName)
{
	if (!CachedSound)
	{
		CachedSound = LoadObject<USoundBase>(nullptr, SoundPath);
		if (!CachedSound)
		{
			UE_LOG(LogTemp, Warning, TEXT("Campus Loop1 failed to load %s: %s."), LogName, SoundPath);
		}
	}

	return CachedSound;
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2EarringSound()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!bTeacherCurrentlySeesPlayer || TeacherSuspicion <= KINDA_SMALL_NUMBER)
	{
		StopLoop2EarringSound();
		return;
	}

	if (!Loop2EarringSound)
	{
		Loop2EarringSound = LoadObject<USoundBase>(nullptr, CampusLoop2EarringSoundPath);
		if (!Loop2EarringSound)
		{
			UE_LOG(LogTemp, Warning, TEXT("Campus Loop2 failed to load earring sound: %s."), CampusLoop2EarringSoundPath);
			return;
		}
	}

	const float SoundDuration = Loop2EarringSound->GetDuration();
	if (SoundDuration <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float SuspicionGainMultiplier = IsHallwayTeacherThreatContext() ? CampusHallwayTeacherSuspicionGainMultiplier : 1.0f;
	const float SyncedSoundDuration = FMath::Max(0.1f, SoundDuration - CampusLoop2EarringDeathTailSeconds);
	const float StartTime = FMath::Clamp(TeacherSuspicion, 0.0f, 1.0f) * SyncedSoundDuration;
	const float PitchMultiplier = FMath::Max(0.1f, SyncedSoundDuration * CampusLoop2TeacherSuspicionGainPerSecond * SuspicionGainMultiplier);
	const float NearFullAlpha = FMath::Clamp((TeacherSuspicion - CampusLoop2EarringNearFullStartRatio) / (1.0f - CampusLoop2EarringNearFullStartRatio), 0.0f, 1.0f);
	const float VolumeMultiplier = CampusLoop2EarringBaseVolume + FMath::SmoothStep(0.0f, 1.0f, NearFullAlpha) * CampusLoop2EarringNearFullExtraVolume;
	if (!Loop2EarringAudioComponent || !Loop2EarringAudioComponent->IsValidLowLevel() || !Loop2EarringAudioComponent->IsPlaying())
	{
		Loop2EarringAudioComponent = UGameplayStatics::SpawnSound2D(World, Loop2EarringSound, VolumeMultiplier, PitchMultiplier, StartTime, nullptr, false, false);
	}
	else
	{
		Loop2EarringAudioComponent->SetVolumeMultiplier(VolumeMultiplier);
		Loop2EarringAudioComponent->SetPitchMultiplier(PitchMultiplier);
	}
}

void UCampusLoop1RuntimeSubsystem::StopLoop2EarringSound()
{
	FadeOutLoop2EarringSound(CampusLoop2EarringStopFadeOutSeconds);
}

void UCampusLoop1RuntimeSubsystem::FadeOutLoop2EarringSound(float FadeOutDuration)
{
	if (Loop2EarringAudioComponent)
	{
		Loop2EarringAudioComponent->FadeOut(FMath::Max(0.0f, FadeOutDuration), 0.0f);
		Loop2EarringAudioComponent = nullptr;
	}
}

void UCampusLoop1RuntimeSubsystem::StartLoop2Bgm(bool bStartLayer1)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!Loop2BgmLayer1Sound)
	{
		Loop2BgmLayer1Sound = LoadObject<USoundBase>(nullptr, CampusLoop2BgmLayer1SoundPath);
		if (USoundWave* Layer1Wave = Cast<USoundWave>(Loop2BgmLayer1Sound))
		{
			Layer1Wave->bLooping = false;
		}
	}
	if (!Loop2BgmLayer2Sound)
	{
		Loop2BgmLayer2Sound = LoadObject<USoundBase>(nullptr, CampusLoop2BgmLayer2SoundPath);
		if (USoundWave* Layer2Wave = Cast<USoundWave>(Loop2BgmLayer2Sound))
		{
			Layer2Wave->bLooping = false;
		}
	}
	if (!Loop2BgmLayer3Sound)
	{
		Loop2BgmLayer3Sound = LoadObject<USoundBase>(nullptr, CampusLoop2BgmLayer3SoundPath);
		if (USoundWave* Layer3Wave = Cast<USoundWave>(Loop2BgmLayer3Sound))
		{
			Layer3Wave->bLooping = false;
		}
	}
	if (Loop2BgmLoopStartTime <= 0.0 && CampusLoop2PersistentBgmLoopStartTime > 0.0)
	{
		Loop2BgmLoopStartTime = CampusLoop2PersistentBgmLoopStartTime;
		Loop2BgmLoopDuration = CampusLoop2PersistentBgmLoopDuration;
	}
	if (bCampusLoop2PersistentBgmHallwayActive)
	{
		bLoop2BgmLayer1FadingOut = true;
		bLoop2BgmLayer3Active = true;
		Loop2BgmLayer1CurrentVolume = 0.0f;
	}

	Loop2BgmLoopDuration = Loop2BgmLayer1Sound ? Loop2BgmLayer1Sound->GetDuration() : 0.0f;
	if (Loop2BgmLoopDuration <= 0.1f)
	{
		for (USoundBase* LayerSound : { Loop2BgmLayer2Sound.Get(), Loop2BgmLayer3Sound.Get() })
		{
			const float LayerDuration = LayerSound ? LayerSound->GetDuration() : 0.0f;
			if (LayerDuration > 0.1f)
			{
				Loop2BgmLoopDuration = LayerDuration;
				break;
			}
		}
	}
	const bool bNeedRestartForSync = Loop2BgmLoopDuration > 0.1f
		&& (FPlatformTime::Seconds() - Loop2BgmLoopStartTime >= Loop2BgmLoopDuration - 0.05f);
	if (bNeedRestartForSync)
	{
		if (Loop2BgmLayer1AudioComponent)
		{
			Loop2BgmLayer1AudioComponent->Stop();
			Loop2BgmLayer1AudioComponent = nullptr;
			CampusLoop2PersistentBgmLayer1Audio = nullptr;
		}
		if (Loop2BgmLayer2AudioComponent)
		{
			Loop2BgmLayer2AudioComponent->Stop();
			Loop2BgmLayer2AudioComponent = nullptr;
			CampusLoop2PersistentBgmLayer2Audio = nullptr;
		}
		if (Loop2BgmLayer3AudioComponent)
		{
			Loop2BgmLayer3AudioComponent->Stop();
			Loop2BgmLayer3AudioComponent = nullptr;
			CampusLoop2PersistentBgmLayer3Audio = nullptr;
		}
	}

	const bool bStartingLoop = Loop2BgmLoopStartTime <= 0.0;
	const float PlaybackOffset = GetLoop2BgmPlaybackOffset();
	if (bStartLayer1 && !bLoop2BgmLayer1FadingOut && Loop2BgmLayer1Sound && (!Loop2BgmLayer1AudioComponent || !Loop2BgmLayer1AudioComponent->IsPlaying()))
	{
		Loop2BgmLayer1AudioComponent = UGameplayStatics::SpawnSound2D(World, Loop2BgmLayer1Sound, CampusLoop2BgmLayer1Volume, 1.0f, PlaybackOffset, nullptr, false, true);
		if (Loop2BgmLayer1AudioComponent)
		{
			Loop2BgmLayer1AudioComponent->bIsUISound = false;
			Loop2BgmLayer1AudioComponent->bAllowSpatialization = false;
			Loop2BgmLayer1CurrentVolume = CampusLoop2BgmLayer1Volume;
			Loop2BgmLayer1AudioComponent->SetVolumeMultiplier(CampusLoop2BgmLayer1Volume);
		}
	}

	if (Loop2BgmLayer2Sound && !Loop2BgmLayer2AudioComponent)
	{
		Loop2BgmLayer2AudioComponent = UGameplayStatics::SpawnSound2D(World, Loop2BgmLayer2Sound, CampusLoop2BgmLayer2KeepAliveVolume, 1.0f, PlaybackOffset, nullptr, false, true);
		if (Loop2BgmLayer2AudioComponent)
		{
			Loop2BgmLayer2AudioComponent->bIsUISound = false;
			Loop2BgmLayer2AudioComponent->bAllowSpatialization = false;
			Loop2BgmLayer2CurrentVolume = 0.0f;
			Loop2BgmLayer2AudioComponent->SetVolumeMultiplier(CampusLoop2BgmLayer2KeepAliveVolume);
		}
	}
	if (Loop2BgmLayer3Sound && !Loop2BgmLayer3AudioComponent)
	{
		Loop2BgmLayer3AudioComponent = UGameplayStatics::SpawnSound2D(World, Loop2BgmLayer3Sound, CampusLoop2BgmLayer3KeepAliveVolume, 1.0f, PlaybackOffset, nullptr, false, true);
		if (Loop2BgmLayer3AudioComponent)
		{
			Loop2BgmLayer3AudioComponent->bIsUISound = false;
			Loop2BgmLayer3AudioComponent->bAllowSpatialization = false;
			Loop2BgmLayer3CurrentVolume = 0.0f;
			Loop2BgmLayer3AudioComponent->SetVolumeMultiplier(CampusLoop2BgmLayer3KeepAliveVolume);
		}
	}
	if (bStartingLoop && (Loop2BgmLayer1AudioComponent || Loop2BgmLayer2AudioComponent || Loop2BgmLayer3AudioComponent))
	{
		Loop2BgmLoopStartTime = FPlatformTime::Seconds() - PlaybackOffset;
		CampusLoop2PersistentBgmLoopStartTime = Loop2BgmLoopStartTime;
		CampusLoop2PersistentBgmLoopDuration = Loop2BgmLoopDuration;
	}
	if (!World->GetTimerManager().IsTimerActive(Loop2BgmTimerHandle))
	{
		World->GetTimerManager().SetTimer(Loop2BgmTimerHandle, this, &UCampusLoop1RuntimeSubsystem::UpdateLoop2Bgm, 0.02f, true);
	}
}

void UCampusLoop1RuntimeSubsystem::StartLoop2HallwayBgm()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const bool bAlreadyInHallwayBgm = bLoop2BgmLayer1FadingOut || bLoop2BgmLayer3Active;
	StartLoop2Bgm(!bAlreadyInHallwayBgm);
	if (!bAlreadyInHallwayBgm && Loop2BgmLayer1AudioComponent)
	{
		Loop2BgmLayer1AudioComponent->FadeOut(CampusLoop2BgmLayer1FadeOutSeconds, 0.0f);
		Loop2BgmLayer1AudioComponent = nullptr;
		CampusLoop2PersistentBgmLayer1Audio = nullptr;
	}
	else if (bAlreadyInHallwayBgm && Loop2BgmLayer1AudioComponent)
	{
		Loop2BgmLayer1AudioComponent->Stop();
		Loop2BgmLayer1AudioComponent = nullptr;
		CampusLoop2PersistentBgmLayer1Audio = nullptr;
	}
	bLoop2BgmLayer1FadingOut = true;
	Loop2BgmLayer1CurrentVolume = 0.0f;
	bLoop2BgmLayer3Active = true;
	bCampusLoop2PersistentBgmHallwayActive = true;
	if (Loop2BgmLayer3AudioComponent)
	{
		if (!Loop2BgmLayer3AudioComponent->IsPlaying())
		{
			Loop2BgmLayer3AudioComponent->Play(GetLoop2BgmPlaybackOffset());
		}
		if (!bAlreadyInHallwayBgm)
		{
			Loop2BgmLayer3CurrentVolume = FMath::Min(Loop2BgmLayer3CurrentVolume, CampusLoop2BgmLayer3KeepAliveVolume);
			Loop2BgmLayer3AudioComponent->SetVolumeMultiplier(CampusLoop2BgmLayer3KeepAliveVolume);
		}
	}
	UpdateLoop2BgmLayer3();
}

void UCampusLoop1RuntimeSubsystem::StopLoop2Bgm()
{
	if (Loop2BgmLayer1AudioComponent)
	{
		Loop2BgmLayer1AudioComponent->Stop();
		Loop2BgmLayer1AudioComponent = nullptr;
	}
	else if (CampusLoop2PersistentBgmLayer1Audio.IsValid())
	{
		CampusLoop2PersistentBgmLayer1Audio->Stop();
	}
	if (Loop2BgmLayer2AudioComponent)
	{
		Loop2BgmLayer2AudioComponent->Stop();
		Loop2BgmLayer2AudioComponent = nullptr;
	}
	else if (CampusLoop2PersistentBgmLayer2Audio.IsValid())
	{
		CampusLoop2PersistentBgmLayer2Audio->Stop();
	}
	if (Loop2BgmLayer3AudioComponent)
	{
		Loop2BgmLayer3AudioComponent->Stop();
		Loop2BgmLayer3AudioComponent = nullptr;
	}
	else if (CampusLoop2PersistentBgmLayer3Audio.IsValid())
	{
		CampusLoop2PersistentBgmLayer3Audio->Stop();
	}
	CampusStopPersistentLoop2BgmAudio();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Loop2BgmTimerHandle);
	}
	bLoop2BgmLayer2Active = false;
	bLoop2BgmLayer3Active = false;
	bLoop2BgmLayer1FadingOut = false;
	Loop2BgmLayer1CurrentVolume = 0.0f;
	Loop2BgmLayer2CurrentVolume = 0.0f;
	Loop2BgmLayer3CurrentVolume = 0.0f;
	Loop2BgmLoopStartTime = 0.0;
	Loop2BgmLoopDuration = 0.0f;
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2Bgm()
{
	if (Loop2BgmLoopDuration > 0.1f && Loop2BgmLoopStartTime > 0.0
		&& FPlatformTime::Seconds() - Loop2BgmLoopStartTime >= Loop2BgmLoopDuration - 0.05f)
	{
		RestartLoop2BgmLoop();
		return;
	}

	UpdateLoop2BgmLayer1();
	UpdateLoop2BgmLayer2();
	UpdateLoop2BgmLayer3();
}

void UCampusLoop1RuntimeSubsystem::RestartLoop2BgmLoop()
{
	if (Loop2BgmLayer1AudioComponent)
	{
		Loop2BgmLayer1AudioComponent->Stop();
		Loop2BgmLayer1AudioComponent = nullptr;
	}
	if (Loop2BgmLayer2AudioComponent)
	{
		Loop2BgmLayer2AudioComponent->Stop();
		Loop2BgmLayer2AudioComponent = nullptr;
	}
	if (Loop2BgmLayer3AudioComponent)
	{
		Loop2BgmLayer3AudioComponent->Stop();
		Loop2BgmLayer3AudioComponent = nullptr;
	}
	CampusLoop2PersistentBgmLayer1Audio = nullptr;
	CampusLoop2PersistentBgmLayer2Audio = nullptr;
	CampusLoop2PersistentBgmLayer3Audio = nullptr;
	Loop2BgmLoopStartTime = 0.0;
	CampusLoop2PersistentBgmLoopStartTime = 0.0;
	StartLoop2Bgm(!bLoop2BgmLayer1FadingOut);
	if (bLoop2BgmLayer1FadingOut && Loop2BgmLayer1AudioComponent)
	{
		Loop2BgmLayer1AudioComponent->Stop();
		Loop2BgmLayer1AudioComponent = nullptr;
		CampusLoop2PersistentBgmLayer1Audio = nullptr;
	}
	if (bLoop2BgmLayer3Active && Loop2BgmLayer3AudioComponent)
	{
		Loop2BgmLayer3CurrentVolume = CampusLoop2BgmLayer3Volume;
		Loop2BgmLayer3AudioComponent->SetVolumeMultiplier(CampusLoop2BgmLayer3Volume);
	}
}

float UCampusLoop1RuntimeSubsystem::GetLoop2BgmPlaybackOffset() const
{
	if (Loop2BgmLoopStartTime <= 0.0 || Loop2BgmLoopDuration <= 0.1f)
	{
		return 0.0f;
	}

	const double Elapsed = FMath::Max(0.0, FPlatformTime::Seconds() - Loop2BgmLoopStartTime);
	return FMath::Fmod(static_cast<float>(Elapsed), Loop2BgmLoopDuration);
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2BgmLayer1()
{
	const UWorld* World = GetWorld();
	if (!Loop2BgmLayer1AudioComponent)
	{
		return;
	}

	if (bLoop2BgmLayer1FadingOut && Loop2BgmLayer1CurrentVolume <= 0.0f)
	{
		Loop2BgmLayer1AudioComponent->Stop();
		Loop2BgmLayer1AudioComponent = nullptr;
		CampusLoop2PersistentBgmLayer1Audio = nullptr;
		return;
	}

	if (!Loop2BgmLayer1AudioComponent->IsPlaying())
	{
		if (bLoop2BgmLayer1FadingOut)
		{
			Loop2BgmLayer1AudioComponent = nullptr;
			CampusLoop2PersistentBgmLayer1Audio = nullptr;
			return;
		}
		Loop2BgmLayer1AudioComponent->Play(GetLoop2BgmPlaybackOffset());
	}

	const float DeltaTime = FMath::Clamp(World ? World->GetDeltaSeconds() : 0.02f, 0.0f, 0.1f);
	if (bLoop2BgmLayer1FadingOut)
	{
		Loop2BgmLayer1CurrentVolume = FMath::Max(0.0f, Loop2BgmLayer1CurrentVolume - (CampusLoop2BgmLayer1Volume / CampusLoop2BgmLayer1FadeOutSeconds) * DeltaTime);
	}
	else
	{
		Loop2BgmLayer1CurrentVolume = CampusLoop2BgmLayer1Volume;
	}
	Loop2BgmLayer1AudioComponent->SetVolumeMultiplier(Loop2BgmLayer1CurrentVolume);
	if (bLoop2BgmLayer1FadingOut && Loop2BgmLayer1CurrentVolume <= 0.0f)
	{
		Loop2BgmLayer1AudioComponent->Stop();
		Loop2BgmLayer1AudioComponent = nullptr;
		CampusLoop2PersistentBgmLayer1Audio = nullptr;
	}
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2BgmLayer2()
{
	const UWorld* World = GetWorld();
	const bool bShouldPlayLayer2 = TeacherSuspicion > CampusLoop2TeacherSuspicionFadeOutThreshold;
	bLoop2BgmLayer2Active = bShouldPlayLayer2;
	if (!Loop2BgmLayer2AudioComponent)
	{
		return;
	}

	if (!Loop2BgmLayer2AudioComponent->IsPlaying())
	{
		Loop2BgmLayer2AudioComponent->Play(GetLoop2BgmPlaybackOffset());
	}

	const float DeltaTime = FMath::Clamp(World ? World->GetDeltaSeconds() : 0.02f, 0.0f, 0.1f);
	const float Intensity = FMath::Clamp(TeacherSuspicion, 0.0f, 1.0f);
	const float TargetVolume = bLoop2BgmLayer2Active ? CampusLoop2BgmLayer2Volume * Intensity : 0.0f;
	const float FadeSpeed = TargetVolume > Loop2BgmLayer2CurrentVolume ? CampusLoop2BgmLayer2FadeUpSpeed : CampusLoop2BgmLayer2FadeDownSpeed;
	Loop2BgmLayer2CurrentVolume = FMath::FInterpTo(Loop2BgmLayer2CurrentVolume, TargetVolume, DeltaTime, FadeSpeed);
	Loop2BgmLayer2AudioComponent->SetVolumeMultiplier(FMath::Max(Loop2BgmLayer2CurrentVolume, CampusLoop2BgmLayer2KeepAliveVolume));
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2BgmLayer3()
{
	const UWorld* World = GetWorld();
	if (!Loop2BgmLayer3AudioComponent)
	{
		return;
	}

	if (!Loop2BgmLayer3AudioComponent->IsPlaying())
	{
		Loop2BgmLayer3AudioComponent->Play(GetLoop2BgmPlaybackOffset());
	}

	const float DeltaTime = FMath::Clamp(World ? World->GetDeltaSeconds() : 0.02f, 0.0f, 0.1f);
	const float TargetVolume = bLoop2BgmLayer3Active ? CampusLoop2BgmLayer3Volume : 0.0f;
	const float Layer3Step = (CampusLoop2BgmLayer3Volume / CampusLoop2BgmLayer3FadeInSeconds) * DeltaTime;
	Loop2BgmLayer3CurrentVolume = bLoop2BgmLayer3Active
		? FMath::Min(TargetVolume, Loop2BgmLayer3CurrentVolume + Layer3Step)
		: FMath::Max(0.0f, Loop2BgmLayer3CurrentVolume - Layer3Step);
	Loop2BgmLayer3AudioComponent->SetVolumeMultiplier(FMath::Max(Loop2BgmLayer3CurrentVolume, CampusLoop2BgmLayer3KeepAliveVolume));
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2VisionFog()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (IConsoleVariable* VolumetricFogCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog")))
	{
		VolumetricFogCVar->Set(1, ECVF_SetByCode);
	}

	if (!Loop2VisionFog)
	{
		TArray<AActor*> FogActors;
		UGameplayStatics::GetAllActorsOfClass(World, AExponentialHeightFog::StaticClass(), FogActors);
		for (AActor* FogActor : FogActors)
		{
			if (FogActor && FogActor->GetFName() == CampusLoop2VisionFogActorName)
			{
				Loop2VisionFog = Cast<AExponentialHeightFog>(FogActor);
				break;
			}
		}
	}

	if (!Loop2VisionFog)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Name = CampusLoop2VisionFogActorName;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Loop2VisionFog = World->SpawnActor<AExponentialHeightFog>(AExponentialHeightFog::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
	}

	if (Loop2VisionFog)
	{
		Loop2VisionFog->SetActorHiddenInGame(false);
		if (UExponentialHeightFogComponent* FogComponent = Loop2VisionFog->GetComponent())
		{
			FogComponent->SetMobility(EComponentMobility::Movable);
			FogComponent->SetFogDensity(0.055f);
			FogComponent->SetFogInscatteringColor(FLinearColor(0.72f, 0.045f, 0.035f, 1.0f));
			FogComponent->SetFogHeightFalloff(0.035f);
			FogComponent->SetStartDistance(0.0f);
			FogComponent->SetVolumetricFog(true);
			FogComponent->VolumetricFogScatteringDistribution = 0.90f;
			FogComponent->VolumetricFogAlbedo = FColor(255, 72, 48);
			FogComponent->VolumetricFogExtinctionScale = 0.14f;
			FogComponent->VolumetricFogDistance = 2600.0f;
			FogComponent->MarkRenderStateDirty();
		}
	}
}

void UCampusLoop1RuntimeSubsystem::ApplyClassroomTraversalCollision() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const TArray<FString> PawnIgnoredClutterTokens = {
		TEXT("Chair_"),
		TEXT("SM_Office_Supplies"),
		TEXT("SM_Stationary"),
		TEXT("Book"),
		TEXT("Paper")
	};

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!CampusActorMatchesAnyToken(Actor, PawnIgnoredClutterTokens))
		{
			continue;
		}

		TArray<UPrimitiveComponent*> PrimitiveComponents;
		Actor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
		FVector BoundsOrigin = Actor->GetActorLocation();
		FVector BoundsExtent = FVector::ZeroVector;
		Actor->GetActorBounds(false, BoundsOrigin, BoundsExtent);
		for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
		{
			if (!PrimitiveComponent)
			{
				continue;
			}

			PrimitiveComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		}

		UBoxComponent* TraversalCollision = nullptr;
		TArray<UBoxComponent*> BoxComponents;
		Actor->GetComponents<UBoxComponent>(BoxComponents);
		for (UBoxComponent* BoxComponent : BoxComponents)
		{
			if (BoxComponent && BoxComponent->GetFName() == CampusTraversalCollisionComponentName)
			{
				TraversalCollision = BoxComponent;
				break;
			}
		}

		if (!TraversalCollision)
		{
			TraversalCollision = NewObject<UBoxComponent>(Actor, CampusTraversalCollisionComponentName);
			TraversalCollision->RegisterComponent();
			Actor->AddInstanceComponent(TraversalCollision);
		}

		if (TraversalCollision)
		{
			TraversalCollision->SetMobility(EComponentMobility::Movable);
			TraversalCollision->AttachToComponent(Actor->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
			TraversalCollision->SetWorldLocation(BoundsOrigin);
			const FVector TraversalExtent(
				FMath::Clamp(BoundsExtent.X * 0.46f, 5.0f, 30.0f),
				FMath::Clamp(BoundsExtent.Y * 0.46f, 5.0f, 30.0f),
				FMath::Clamp(BoundsExtent.Z * 0.72f, 4.0f, 72.0f));
			TraversalCollision->SetBoxExtent(TraversalExtent, false);
			TraversalCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			TraversalCollision->SetCollisionObjectType(ECC_WorldStatic);
			TraversalCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
			TraversalCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			TraversalCollision->SetGenerateOverlapEvents(false);
			TraversalCollision->SetHiddenInGame(true);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::RestoreGameInput() const
{
	UWorld* World = GetWorld();
	APlayerController* PlayerController = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	if (!PlayerController)
	{
		return;
	}

	PlayerController->SetPause(false);
	PlayerController->SetInputMode(FInputModeGameOnly());
	PlayerController->bShowMouseCursor = false;
	PlayerController->ResetIgnoreMoveInput();
	PlayerController->ResetIgnoreLookInput();
	RestorePlayerCameraView();

	if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(World, 0))
	{
		if (ACampusHorrorPlayerCharacter* CampusCharacter = Cast<ACampusHorrorPlayerCharacter>(Pawn))
		{
			CampusCharacter->SetExamSeatedCamera(false);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2Actors()
{
	EnsureLoop2PasswordNoteInteraction();
	EnsureLoop2CabinetInteraction();
	EnsureLoop2PlacedKeyInteraction();
	RefreshLoop2PlacedKeyAvailability();
	EnsureLoop2PlacedDoorInteractions();
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2PasswordNoteInteraction()
{
	if (PlayerHasLoop2Item(CampusLoop2PasswordNoteItemId))
	{
		if (AActor* ExistingNote = FindLoop2PasswordNoteActor())
		{
			ExistingNote->SetActorHiddenInGame(true);
			ExistingNote->SetActorEnableCollision(false);
		}
		if (Loop2PasswordNoteHintLight)
		{
			Loop2PasswordNoteHintLight->SetVisibility(false, true);
		}
		Loop2PasswordNoteActor = nullptr;
		Loop2PasswordNoteInteractable = nullptr;
		Loop2PasswordNotePickup = nullptr;
		Loop2PasswordNoteHintLight = nullptr;
		return;
	}

	Loop2PasswordNoteActor = FindLoop2PasswordNoteActor();
	const bool bUsingPlacedPasswordNote = Loop2PasswordNoteActor != nullptr;
	if (bUsingPlacedPasswordNote && !bHasLoop2PasswordNoteInitialTransform)
	{
		Loop2PasswordNoteActor->Tags.AddUnique(FName(CampusLoop2PasswordNoteActorName));
		Loop2PasswordNoteInitialTransform = Loop2PasswordNoteActor->GetActorTransform();
		bHasLoop2PasswordNoteInitialTransform = true;
	}
	if (!Loop2PasswordNoteActor)
	{
		UWorld* World = GetWorld();
		UStaticMesh* NoteMesh = LoadObject<UStaticMesh>(nullptr, CampusLoop2PasswordNoteMeshPath);
		if (!World || !NoteMesh)
		{
			return;
		}

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Name = FName(CampusLoop2PasswordNoteActorName);
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* NoteMeshActor = World->SpawnActor<AStaticMeshActor>(CampusLoop2PasswordNoteLocation, CampusLoop2PasswordNoteRotation, SpawnParameters);
		if (!NoteMeshActor)
		{
			return;
		}

		Loop2PasswordNoteActor = NoteMeshActor;
		NoteMeshActor->Tags.AddUnique(FName(CampusLoop2PasswordNoteActorName));
		if (UStaticMeshComponent* MeshComponent = NoteMeshActor->GetStaticMeshComponent())
		{
			MeshComponent->SetMobility(EComponentMobility::Movable);
			MeshComponent->SetStaticMesh(NoteMesh);
			MeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
			MeshComponent->SetGenerateOverlapEvents(false);
		}
		NoteMeshActor->SetActorScale3D(CampusLoop2PasswordNoteScale);
	}
	else if (UStaticMeshComponent* MeshComponent = Loop2PasswordNoteActor->FindComponentByClass<UStaticMeshComponent>())
	{
		MeshComponent->SetMobility(EComponentMobility::Movable);
	}

	UBoxComponent* InteractionBox = FindObject<UBoxComponent>(Loop2PasswordNoteActor, TEXT("Loop2PasswordNoteInteractionBounds"));
	if (!InteractionBox)
	{
		InteractionBox = NewObject<UBoxComponent>(Loop2PasswordNoteActor, TEXT("Loop2PasswordNoteInteractionBounds"));
		InteractionBox->RegisterComponent();
		Loop2PasswordNoteActor->AddInstanceComponent(InteractionBox);
		InteractionBox->AttachToComponent(Loop2PasswordNoteActor->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	}
	if (InteractionBox)
	{
		InteractionBox->SetMobility(EComponentMobility::Movable);
		InteractionBox->SetBoxExtent(FVector(70.0f, 55.0f, 42.0f));
		InteractionBox->SetRelativeLocation(FVector(0.0f, 0.0f, 28.0f));
		InteractionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		InteractionBox->SetCollisionObjectType(ECC_WorldDynamic);
		InteractionBox->SetCollisionResponseToAllChannels(ECR_Ignore);
		InteractionBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		InteractionBox->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
		InteractionBox->SetHiddenInGame(true);
	}

	Loop2PasswordNoteActor->SetActorHiddenInGame(false);
	Loop2PasswordNoteActor->SetActorEnableCollision(true);
	if (!bUsingPlacedPasswordNote)
	{
		PlaceActorVisualBottomAtFloor(Loop2PasswordNoteActor, CampusLoop2PasswordNoteLocation, CampusLoop2PasswordNoteRotation, CampusLoop2PasswordNoteScale, CampusLoop2PickupFloorZ);
	}

	if (USpotLightComponent* LegacyHintSpotLight = FindObject<USpotLightComponent>(Loop2PasswordNoteActor, TEXT("Loop2PasswordNoteHintLight")))
	{
		LegacyHintSpotLight->DestroyComponent();
	}
	if (UProceduralMeshComponent* LegacyHintConeComponent = FindObject<UProceduralMeshComponent>(Loop2PasswordNoteActor, CampusLoop2PasswordNoteHintConeComponentName))
	{
		LegacyHintConeComponent->DestroyComponent();
	}

	Loop2PasswordNoteHintLight = FindObject<UPointLightComponent>(Loop2PasswordNoteActor, TEXT("Loop2PasswordNoteHintLight"));
	if (!Loop2PasswordNoteHintLight)
	{
		Loop2PasswordNoteHintLight = NewObject<UPointLightComponent>(Loop2PasswordNoteActor, TEXT("Loop2PasswordNoteHintLight"));
		Loop2PasswordNoteHintLight->SetMobility(EComponentMobility::Movable);
		Loop2PasswordNoteHintLight->SetupAttachment(Loop2PasswordNoteActor->GetRootComponent());
		Loop2PasswordNoteHintLight->RegisterComponent();
		Loop2PasswordNoteActor->AddInstanceComponent(Loop2PasswordNoteHintLight);
	}
	if (Loop2PasswordNoteHintLight)
	{
		Loop2PasswordNoteHintLight->SetRelativeLocation(FVector(0.0f, 0.0f, 28.0f));
		Loop2PasswordNoteHintLight->SetLightColor(CampusLoop2PasswordNoteHintLightColor);
		Loop2PasswordNoteHintLight->SetIntensity(CampusLoop2PasswordNoteHintLightIntensity);
		Loop2PasswordNoteHintLight->SetAttenuationRadius(CampusLoop2PasswordNoteHintLightRadius);
		Loop2PasswordNoteHintLight->SetSourceRadius(18.0f);
		Loop2PasswordNoteHintLight->SetCastShadows(false);
		Loop2PasswordNoteHintLight->SetVisibility(true, true);
	}

	Loop2PasswordNoteInteractable = Loop2PasswordNoteActor->FindComponentByClass<UCampusInteractableComponent>();
	if (!Loop2PasswordNoteInteractable)
	{
		Loop2PasswordNoteInteractable = NewObject<UCampusInteractableComponent>(Loop2PasswordNoteActor, TEXT("Loop2PasswordNoteInteractable"));
		Loop2PasswordNoteInteractable->RegisterComponent();
		Loop2PasswordNoteActor->AddInstanceComponent(Loop2PasswordNoteInteractable);
	}

	if (Loop2PasswordNoteInteractable)
	{
		Loop2PasswordNoteInteractable->InteractionText = NSLOCTEXT("CampusHorror", "PasswordNotePickupInteractionText", "拾取纸条");
		Loop2PasswordNoteInteractable->bCanInteract = true;
		Loop2PasswordNoteInteractable->bRestrictToLoopState = true;
		Loop2PasswordNoteInteractable->RequiredLoopState = ECampusLoopState::Loop2_StealthChase;
	}

	Loop2PasswordNotePickup = Loop2PasswordNoteActor->FindComponentByClass<UCampusPickupComponent>();
	if (!Loop2PasswordNotePickup)
	{
		Loop2PasswordNotePickup = NewObject<UCampusPickupComponent>(Loop2PasswordNoteActor, TEXT("Loop2PasswordNotePickup"));
		Loop2PasswordNotePickup->bAutoBindInteractable = false;
		Loop2PasswordNotePickup->RegisterComponent();
		Loop2PasswordNoteActor->AddInstanceComponent(Loop2PasswordNotePickup);
	}

	if (Loop2PasswordNotePickup && Loop2PasswordNoteInteractable)
	{
		Loop2PasswordNotePickup->InteractionText = NSLOCTEXT("CampusHorror", "PasswordNotePickupInteractionTextAlt", "拾取纸条");
		Loop2PasswordNotePickup->ItemId = CampusLoop2PasswordNoteItemId;
		Loop2PasswordNotePickup->Count = 1;
		Loop2PasswordNotePickup->bDestroyOwnerAfterPickup = false;
		Loop2PasswordNotePickup->PickupFlyArcHeight = 0.0f;
		Loop2PasswordNotePickup->OnPickedUp.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoop2PasswordNotePickedUp);
		Loop2PasswordNotePickup->OnPickedUp.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoop2PasswordNotePickedUp);
		Loop2PasswordNotePickup->BindInteractable(Loop2PasswordNoteInteractable);
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2CabinetInteraction()
{
	Loop2CabinetDoorActor = FindLoop2CabinetDoorActor();
	if (!Loop2CabinetDoorActor)
	{
		return;
	}

	Loop2CabinetDoorActor->SetActorHiddenInGame(false);
	Loop2CabinetDoorActor->SetActorEnableCollision(true);

	TArray<USceneComponent*> DoorSceneComponents;
	Loop2CabinetDoorActor->GetComponents<USceneComponent>(DoorSceneComponents);
	for (USceneComponent* SceneComponent : DoorSceneComponents)
	{
		if (SceneComponent)
		{
			SceneComponent->SetMobility(EComponentMobility::Movable);
		}
	}

	if (UStaticMeshComponent* StaticMeshComponent = Loop2CabinetDoorActor->FindComponentByClass<UStaticMeshComponent>())
	{
		StaticMeshComponent->SetMobility(EComponentMobility::Movable);
		StaticMeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
	}

	Loop2CabinetDoorInteractable = Loop2CabinetDoorActor->FindComponentByClass<UCampusInteractableComponent>();
	if (!Loop2CabinetDoorInteractable)
	{
		Loop2CabinetDoorInteractable = NewObject<UCampusInteractableComponent>(Loop2CabinetDoorActor, TEXT("Loop2CabinetDoorInteractable"));
		Loop2CabinetDoorInteractable->RegisterComponent();
		Loop2CabinetDoorActor->AddInstanceComponent(Loop2CabinetDoorInteractable);
	}

	if (Loop2CabinetDoorInteractable)
	{
		Loop2CabinetDoorInteractable->InteractionText = NSLOCTEXT("CampusHorror", "CabinetDoorLockedInteractionText", "需要写有密码的纸条");
		Loop2CabinetDoorInteractable->bCanInteract = true;
		Loop2CabinetDoorInteractable->bRestrictToLoopState = true;
		Loop2CabinetDoorInteractable->RequiredLoopState = ECampusLoopState::Loop2_StealthChase;
	}

	Loop2CabinetDoorComponent = Loop2CabinetDoorActor->FindComponentByClass<UCampusDoorComponent>();
	if (!Loop2CabinetDoorComponent)
	{
		Loop2CabinetDoorComponent = NewObject<UCampusDoorComponent>(Loop2CabinetDoorActor, TEXT("Loop2CabinetDoorComponent"));
		Loop2CabinetDoorComponent->bAutoBindInteractable = false;
		Loop2CabinetDoorComponent->RegisterComponent();
		Loop2CabinetDoorActor->AddInstanceComponent(Loop2CabinetDoorComponent);
	}

	if (Loop2CabinetDoorComponent && Loop2CabinetDoorInteractable)
	{
		Loop2CabinetDoorComponent->RequiredItemId = CampusLoop2PasswordNoteItemId;
		Loop2CabinetDoorComponent->bConsumeRequiredItem = false;
		Loop2CabinetDoorComponent->bDisableCollisionOnOpen = true;
		Loop2CabinetDoorComponent->bAnimateOwnerOnOpen = true;
		Loop2CabinetDoorComponent->OpenYawDegrees = -92.0f;
		Loop2CabinetDoorComponent->bUseMeshBoundsAsOpenPivot = true;
		Loop2CabinetDoorComponent->BoundsOpenPivotSide = 1.0f;
		Loop2CabinetDoorComponent->OpenTravelDelaySeconds = 0.55f;
		Loop2CabinetDoorComponent->TravelLevelName = NAME_None;
		Loop2CabinetDoorComponent->OpenSoundOverride = LoadObject<USoundBase>(nullptr, CampusLoop2CabinetDoorSoundPath);
		Loop2CabinetDoorComponent->OpenSoundVolume = 1.45f;
		Loop2CabinetDoorComponent->InteractionText = NSLOCTEXT("CampusHorror", "CabinetDoorOpenInteractionText", "打开柜门");
		Loop2CabinetDoorComponent->LockedInteractionText = NSLOCTEXT("CampusHorror", "CabinetDoorNeedNoteInteractionText", "需要写有密码的纸条");
		Loop2CabinetDoorComponent->OnDoorOpened.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoop2CabinetOpened);
		Loop2CabinetDoorComponent->OnDoorOpened.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleLoop2CabinetOpened);
		Loop2CabinetDoorComponent->BindInteractable(Loop2CabinetDoorInteractable);
	}

	if (!Loop2CabinetHintLight)
	{
		Loop2CabinetHintLight = NewObject<UPointLightComponent>(Loop2CabinetDoorActor, TEXT("Loop2CabinetHintLight"));
		Loop2CabinetHintLight->SetMobility(EComponentMobility::Movable);
		Loop2CabinetHintLight->SetupAttachment(Loop2CabinetDoorActor->GetRootComponent());
		Loop2CabinetHintLight->RegisterComponent();
		Loop2CabinetDoorActor->AddInstanceComponent(Loop2CabinetHintLight);
	}

	if (Loop2CabinetHintLight)
	{
		Loop2CabinetHintLight->SetRelativeLocation(FVector(-18.0f, 0.0f, 22.0f));
		Loop2CabinetHintLight->SetLightColor(FLinearColor(1.0f, 0.06f, 0.03f, 1.0f));
		Loop2CabinetHintLight->SetIntensity(260.0f);
		Loop2CabinetHintLight->SetAttenuationRadius(120.0f);
		Loop2CabinetHintLight->SetSourceRadius(24.0f);
		Loop2CabinetHintLight->SetCastShadows(false);
		Loop2CabinetHintLight->SetVisibility(true, true);
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2PlacedKeyInteraction()
{
	Loop2PlacedKeyActor = FindLoop2PlacedKeyActor();
	const bool bUsingPlacedArtKey = Loop2PlacedKeyActor != nullptr;
	if (!Loop2PlacedKeyActor)
	{
		if (UStaticMesh* KeyMesh = LoadObject<UStaticMesh>(nullptr, CampusLoop2PlacedKeyMeshPath))
		{
			Loop2PlacedKeyActor = SpawnLoop2PlacedKeyActor(KeyMesh);
			UE_LOG(LogTemp, Warning, TEXT("Campus Loop2 key actor was missing; spawned fallback key actor=%s mesh=%s."),
				Loop2PlacedKeyActor ? *Loop2PlacedKeyActor->GetName() : TEXT("None"), CampusLoop2PlacedKeyMeshPath);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Campus Loop2 key actor missing and fallback key mesh failed to load: %s."), CampusLoop2PlacedKeyMeshPath);
			return;
		}
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("Campus Loop2 found placed key actor=%s label=%s."),
			*Loop2PlacedKeyActor->GetName(), *Loop2PlacedKeyActor->GetActorNameOrLabel());
	}

	if (!Loop2PlacedKeyActor)
	{
		UE_LOG(LogTemp, Error, TEXT("Campus Loop2 key setup failed: no key actor after fallback."));
		return;
	}

	Loop2PlacedKeyActor->SetActorHiddenInGame(false);
	Loop2PlacedKeyActor->SetActorEnableCollision(true);
	TArray<UPrimitiveComponent*> KeyPrimitiveComponents;
	Loop2PlacedKeyActor->GetComponents<UPrimitiveComponent>(KeyPrimitiveComponents);
	for (UPrimitiveComponent* PrimitiveComponent : KeyPrimitiveComponents)
	{
		if (PrimitiveComponent)
		{
			PrimitiveComponent->SetMobility(EComponentMobility::Movable);
			PrimitiveComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			PrimitiveComponent->SetGenerateOverlapEvents(false);
		}
	}
	if (!bUsingPlacedArtKey)
	{
		PlaceActorVisualBottomAtFloor(Loop2PlacedKeyActor, CampusLoop2CabinetKeyLocation, CampusLoop2CabinetKeyRotation, CampusLoop2CabinetKeyScale, CampusLoop2PickupFloorZ);
	}
	if (!bHasLoop2PlacedKeyInitialTransform)
	{
		Loop2PlacedKeyInitialTransform = Loop2PlacedKeyActor->GetActorTransform();
		bHasLoop2PlacedKeyInitialTransform = true;
	}
	UE_LOG(LogTemp, Warning, TEXT("Campus Loop2 key placed actor=%s location=%s rotation=%s scale=%s hidden=%d collision=%d."),
		*Loop2PlacedKeyActor->GetName(),
		*Loop2PlacedKeyActor->GetActorLocation().ToString(),
		*Loop2PlacedKeyActor->GetActorRotation().ToString(),
		*Loop2PlacedKeyActor->GetActorScale3D().ToString(),
		Loop2PlacedKeyActor->IsHidden(),
		Loop2PlacedKeyActor->GetActorEnableCollision());

	Loop2PlacedKeyInteractable = Loop2PlacedKeyActor->FindComponentByClass<UCampusInteractableComponent>();
	if (!Loop2PlacedKeyInteractable)
	{
		Loop2PlacedKeyInteractable = NewObject<UCampusInteractableComponent>(Loop2PlacedKeyActor, TEXT("Loop2PlacedKeyInteractable"));
		Loop2PlacedKeyInteractable->RegisterComponent();
		Loop2PlacedKeyActor->AddInstanceComponent(Loop2PlacedKeyInteractable);
	}

	if (Loop2PlacedKeyInteractable)
	{
		Loop2PlacedKeyInteractable->InteractionText = NSLOCTEXT("CampusHorror", "PlacedKeyPickupInteractionText", "拾取钥匙");
		Loop2PlacedKeyInteractable->bCanInteract = false;
		Loop2PlacedKeyInteractable->bRestrictToLoopState = true;
		Loop2PlacedKeyInteractable->RequiredLoopState = ECampusLoopState::Loop2_StealthChase;
	}

	Loop2PlacedKeyPickup = Loop2PlacedKeyActor->FindComponentByClass<UCampusPickupComponent>();
	if (!Loop2PlacedKeyPickup)
	{
		Loop2PlacedKeyPickup = NewObject<UCampusPickupComponent>(Loop2PlacedKeyActor, TEXT("Loop2PlacedKeyPickup"));
		Loop2PlacedKeyPickup->bAutoBindInteractable = false;
		Loop2PlacedKeyPickup->RegisterComponent();
		Loop2PlacedKeyActor->AddInstanceComponent(Loop2PlacedKeyPickup);
	}

	if (Loop2PlacedKeyPickup && Loop2PlacedKeyInteractable)
	{
		Loop2PlacedKeyPickup->InteractionText = NSLOCTEXT("CampusHorror", "PlacedKeyPickupInteractionTextAlt", "拾取钥匙");
		Loop2PlacedKeyPickup->ItemId = CampusLoop2ClassroomKeyItemId;
		Loop2PlacedKeyPickup->Count = 1;
		Loop2PlacedKeyPickup->bDestroyOwnerAfterPickup = false;
		Loop2PlacedKeyPickup->PickupFlyArcHeight = 0.0f;
		Loop2PlacedKeyPickup->BindInteractable(Loop2PlacedKeyInteractable);
	}

	RefreshLoop2PlacedKeyAvailability();
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2PlacedDoorInteractions()
{
	TArray<AActor*> DoorActors;
	FindLoop2PlacedDoorActors(DoorActors);
	for (AActor* DoorActor : DoorActors)
	{
		if (!DoorActor)
		{
			continue;
		}

		DoorActor->SetActorHiddenInGame(false);
		DoorActor->SetActorEnableCollision(true);
		TArray<USceneComponent*> DoorSceneComponents;
		DoorActor->GetComponents<USceneComponent>(DoorSceneComponents);
		for (USceneComponent* SceneComponent : DoorSceneComponents)
		{
			if (SceneComponent)
			{
				SceneComponent->SetMobility(EComponentMobility::Movable);
			}
		}

		if (UStaticMeshComponent* StaticMeshComponent = DoorActor->FindComponentByClass<UStaticMeshComponent>())
		{
			StaticMeshComponent->SetMobility(EComponentMobility::Movable);
			StaticMeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
		}

		UCampusInteractableComponent* DoorInteractable = DoorActor->FindComponentByClass<UCampusInteractableComponent>();
		if (!DoorInteractable)
		{
			DoorInteractable = NewObject<UCampusInteractableComponent>(DoorActor, TEXT("Loop2PlacedDoorInteractable"));
			DoorInteractable->RegisterComponent();
			DoorActor->AddInstanceComponent(DoorInteractable);
		}

		if (DoorInteractable)
		{
			DoorInteractable->InteractionText = NSLOCTEXT("CampusHorror", "PlacedDoorInteractionText", "需要钥匙");
			DoorInteractable->bCanInteract = true;
			DoorInteractable->bRestrictToLoopState = true;
			DoorInteractable->RequiredLoopState = ECampusLoopState::Loop2_StealthChase;
		}

		UCampusDoorComponent* DoorComponent = DoorActor->FindComponentByClass<UCampusDoorComponent>();
		if (!DoorComponent)
		{
			DoorComponent = NewObject<UCampusDoorComponent>(DoorActor, TEXT("Loop2PlacedDoorComponent"));
			DoorComponent->bAutoBindInteractable = false;
			DoorComponent->RegisterComponent();
			DoorActor->AddInstanceComponent(DoorComponent);
		}

		if (DoorComponent && DoorInteractable)
		{
			DoorComponent->RequiredItemId = CampusLoop2ClassroomKeyItemId;
			DoorComponent->bConsumeRequiredItem = false;
			DoorComponent->bDisableCollisionOnOpen = true;
			DoorComponent->bAnimateOwnerOnOpen = false;
			DoorComponent->OpenYawDegrees = DoorActor->GetActorNameOrLabel().Contains(TEXT("Door_01_SM2")) ? -92.0f : 92.0f;
			DoorComponent->bUseMeshBoundsAsOpenPivot = true;
			DoorComponent->BoundsOpenPivotSide = DoorActor->GetActorNameOrLabel().Contains(TEXT("Door_01_SM2")) ? 1.0f : -1.0f;
			DoorComponent->OpenTravelDelaySeconds = 0.45f;
			DoorComponent->TravelLevelName = CampusLoop2HallwayLevelName;
			DoorComponent->InteractionText = NSLOCTEXT("CampusHorror", "PlacedDoorOpenInteractionText", "开门");
			DoorComponent->LockedInteractionText = NSLOCTEXT("CampusHorror", "PlacedDoorLockedInteractionText", "需要钥匙");
			DoorComponent->BindInteractable(DoorInteractable);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureLoop2TeacherVision()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (CampusIsHallwayMap(World))
	{
		EnsureHallwayPreviewTeacher();
		return;
	}

	const bool bWasTeacherVisionActive = bLoop2TeacherVisionActive;
	AActor* ExistingTeacherBeforeEnsure = FindLoopTeacherActor();
	const bool bHadTeacherBeforeEnsure = ExistingTeacherBeforeEnsure != nullptr;
	const FVector TeacherLocationBeforeEnsure = ExistingTeacherBeforeEnsure ? ExistingTeacherBeforeEnsure->GetActorLocation() : FVector::ZeroVector;
	const FRotator TeacherRotationBeforeEnsure = ExistingTeacherBeforeEnsure ? ExistingTeacherBeforeEnsure->GetActorRotation() : FRotator::ZeroRotator;
	LoopTeacherActor = EnsureLoop2TeacherActor();
	if (!LoopTeacherActor)
	{
		return;
	}
	if (CampusShouldLogLoop2Teacher() && bHadTeacherBeforeEnsure)
	{
		const FVector TeacherLocationAfterEnsure = LoopTeacherActor->GetActorLocation();
		const FRotator TeacherRotationAfterEnsure = LoopTeacherActor->GetActorRotation();
		const float EnsureMoveDistance = FVector::Dist(TeacherLocationBeforeEnsure, TeacherLocationAfterEnsure);
		const float EnsureYawDelta = FMath::Abs(FMath::FindDeltaAngleDegrees(TeacherRotationBeforeEnsure.Yaw, TeacherRotationAfterEnsure.Yaw));
		const bool bEnsureMovedActor = bWasTeacherVisionActive && EnsureMoveDistance > CampusLoop2TeacherTeleportSlack;
		const bool bEnsureRotatedActor = bWasTeacherVisionActive && EnsureYawDelta > CampusLoop2TeacherOrientationMismatchDegrees;
		UE_LOG(LogTemp, Warning, TEXT("Campus TeacherDiag ensureMovedActor=%d ensureRotatedActor=%d activeBefore=%d before=%s beforeRot=%s after=%s afterRot=%s move=%.2f yawDelta=%.1f."),
			bEnsureMovedActor,
			bEnsureRotatedActor,
			bWasTeacherVisionActive,
			*TeacherLocationBeforeEnsure.ToString(),
			*TeacherRotationBeforeEnsure.ToString(),
			*TeacherLocationAfterEnsure.ToString(),
			*TeacherRotationAfterEnsure.ToString(),
			EnsureMoveDistance,
			EnsureYawDelta);
	}

	TeacherBaseRotation = LoopTeacherActor->GetActorRotation();
	if (!bWasTeacherVisionActive)
	{
		TeacherVisionActivatedTime = World->TimeSeconds;
		ResetTeacherSuspicionState();
		LastTeacherSuspicionUpdateTime = World->TimeSeconds;
		bTeacherPatrolMovingForward = false;
		bTeacherCurrentlySeesPlayer = false;
		bTeacherResetQueued = false;
		bTeacherDebugScreenshotRequested = false;
		ResetLoop2TeacherTransformDiagnostics();
		const FRotator StartAtSweepEdge(TeacherBaseRotation.Pitch, TeacherBaseRotation.Yaw + CampusLoop2TeacherSweepHalfAngleDegrees, TeacherBaseRotation.Roll);
		LoopTeacherActor->SetActorRotation(StartAtSweepEdge);
	}
	LoopTeacherActor->SetActorHiddenInGame(false);
	LoopTeacherActor->SetActorEnableCollision(true);
	LoopTeacherVisionPivot = EnsureLoop2TeacherVisionPivot();
	UpdateLoop2TeacherVisionPivotTransform(TEXT("setup"));
	if (CampusShouldLogLoop2Teacher())
	{
		UE_LOG(LogTemp, Log, TEXT("Campus Loop2 teacher setup actor=%s label=%s loc=%s rot=%s sweepHalfAngle=%.1f turnSpeed=%.1f."),
			*LoopTeacherActor->GetName(),
			*LoopTeacherActor->GetActorNameOrLabel(),
			*LoopTeacherActor->GetActorLocation().ToString(),
			*LoopTeacherActor->GetActorRotation().ToString(),
			CampusLoop2TeacherSweepHalfAngleDegrees,
			CampusLoop2TeacherTurnSpeedDegreesPerSecond);
	}
	TArray<UStaticMeshComponent*> LegacyStaticMeshComponents;
	LoopTeacherActor->GetComponents<UStaticMeshComponent>(LegacyStaticMeshComponents);
	for (UStaticMeshComponent* LegacyStaticMeshComponent : LegacyStaticMeshComponents)
	{
		if (LegacyStaticMeshComponent && LegacyStaticMeshComponent->GetFName() == FName(TEXT("Loop2TeacherVisionCone")))
		{
			LegacyStaticMeshComponent->DestroyComponent();
		}
	}
	TArray<UProceduralMeshComponent*> RuntimeVisionMeshComponents;
	LoopTeacherActor->GetComponents<UProceduralMeshComponent>(RuntimeVisionMeshComponents);
	for (UProceduralMeshComponent* RuntimeVisionMeshComponent : RuntimeVisionMeshComponents)
	{
		if (RuntimeVisionMeshComponent && RuntimeVisionMeshComponent->GetFName() == FName(TEXT("Loop2TeacherVisionFloor")))
		{
			RuntimeVisionMeshComponent->DestroyComponent();
		}
	}
	LoopTeacherVisionDetector = LoopTeacherActor->FindComponentByClass<UCampusVisionDetectorComponent>();
	if (!LoopTeacherVisionDetector)
	{
		LoopTeacherVisionDetector = NewObject<UCampusVisionDetectorComponent>(LoopTeacherActor, TEXT("Loop2TeacherVisionDetector"));
		LoopTeacherVisionDetector->bAutoStart = false;
		LoopTeacherVisionDetector->RegisterComponent();
		LoopTeacherActor->AddInstanceComponent(LoopTeacherVisionDetector);
	}

	if (LoopTeacherVisionDetector)
	{
		LoopTeacherVisionDetector->DetectionDistance = CampusLoop2TeacherDetectionDistance;
		LoopTeacherVisionDetector->HorizontalAngleDegrees = CampusLoop2TeacherHorizontalAngle;
		LoopTeacherVisionDetector->VerticalAngleDegrees = CampusLoop2TeacherVerticalAngle;
		LoopTeacherVisionDetector->VisionOriginComponent = LoopTeacherVisionPivot;
		LoopTeacherVisionDetector->EyeHeightOffset = LoopTeacherVisionPivot ? 0.0f : CampusLoop2TeacherEyeHeightOffset;
		LoopTeacherVisionDetector->DetectionInterval = CampusLoop2TeacherDetectionInterval;
		LoopTeacherVisionDetector->bRequireLineOfSight = true;
		LoopTeacherVisionDetector->TraceChannel = ECC_Visibility;
		LoopTeacherVisionDetector->bUseTargetEyePointOnly = false;
		LoopTeacherVisionDetector->bDebugVision = CampusShouldLogLoop2Teacher();
		LoopTeacherVisionDetector->CrouchedEyePointLowerAmount = 28.0f;
		LoopTeacherVisionDetector->CrouchedBodySampleHeightAlpha = 0.16f;
		LoopTeacherVisionDetector->OnTargetSpotted.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetSpotted);
		LoopTeacherVisionDetector->OnTargetLost.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetLost);
		LoopTeacherVisionDetector->OnTargetSpotted.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetSpotted);
		LoopTeacherVisionDetector->OnTargetLost.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetLost);
		LoopTeacherVisionDetector->StartDetection();
	}

	if (!LoopTeacherVisionBeam)
	{
		LoopTeacherVisionBeam = NewObject<USpotLightComponent>(LoopTeacherActor, TEXT("Loop2TeacherVisionBeam"));
		LoopTeacherVisionBeam->SetupAttachment(LoopTeacherVisionPivot ? LoopTeacherVisionPivot.Get() : LoopTeacherActor->GetRootComponent());
		LoopTeacherVisionBeam->RegisterComponent();
		LoopTeacherActor->AddInstanceComponent(LoopTeacherVisionBeam);
	}

	if (LoopTeacherVisionBeam)
	{
		if (LoopTeacherVisionPivot)
		{
			LoopTeacherVisionBeam->AttachToComponent(LoopTeacherVisionPivot, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
		LoopTeacherVisionBeam->SetRelativeLocation(FVector::ZeroVector);
		LoopTeacherVisionBeam->SetRelativeRotation(CampusLoop2TeacherVisionBeamRelativeRotation);
		LoopTeacherVisionBeam->SetMobility(EComponentMobility::Movable);
		LoopTeacherVisionBeam->SetLightColor(CampusLoop2DangerLightColor);
		LoopTeacherVisionBeam->SetIntensity(13500.0f);
		LoopTeacherVisionBeam->SetAttenuationRadius(CampusLoop2TeacherDetectionDistance);
		LoopTeacherVisionBeam->SetInnerConeAngle(FMath::Max(10.0f, CampusLoop2TeacherHorizontalAngle * 0.34f));
		LoopTeacherVisionBeam->SetOuterConeAngle(CampusLoop2TeacherHorizontalAngle * 0.5f);
		LoopTeacherVisionBeam->SetVolumetricScatteringIntensity(95.0f);
		LoopTeacherVisionBeam->SetCastShadows(true);
		LoopTeacherVisionBeam->SetVisibility(true, true);
		if (CampusShouldLogLoop2Teacher())
		{
			UE_LOG(LogTemp, Log, TEXT("Campus Loop2 teacher vision beam loc=%s rot=%s origin=%s distance=%.1f hAngle=%.1f vAngle=%.1f."),
				*LoopTeacherVisionBeam->GetComponentLocation().ToString(),
				*LoopTeacherVisionBeam->GetComponentRotation().ToString(),
				LoopTeacherVisionPivot ? *LoopTeacherVisionPivot->GetComponentLocation().ToString() : TEXT("None"),
				CampusLoop2TeacherDetectionDistance,
				CampusLoop2TeacherHorizontalAngle,
				CampusLoop2TeacherVerticalAngle);
		}
	}

	UProceduralMeshComponent* VisionConeComponent = CampusEnsureLoop2TeacherVisionConeComponent(LoopTeacherActor, LoopTeacherVisionPivot);
	if (VisionConeComponent)
	{
		if (LoopTeacherVisionPivot)
		{
			VisionConeComponent->AttachToComponent(LoopTeacherVisionPivot, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}

		CampusBuildLoop2TeacherVisionConeMesh(VisionConeComponent);
		const float ConeLength = CampusLoop2TeacherDetectionDistance;
		const float ConeHalfWidth = FMath::Tan(FMath::DegreesToRadians(CampusLoop2TeacherHorizontalAngle * 0.5f)) * ConeLength;
		const float ConeHalfHeight = FMath::Tan(FMath::DegreesToRadians(CampusLoop2TeacherVerticalAngle * 0.5f)) * ConeLength;
		VisionConeComponent->SetMobility(EComponentMobility::Movable);
		VisionConeComponent->SetRelativeLocation(FVector::ZeroVector);
		VisionConeComponent->SetRelativeRotation(FRotator::ZeroRotator);
		VisionConeComponent->SetRelativeScale3D(FVector::OneVector);
		VisionConeComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		VisionConeComponent->SetGenerateOverlapEvents(false);
		VisionConeComponent->SetCastShadow(false);
		VisionConeComponent->SetHiddenInGame(false, true);
		VisionConeComponent->SetVisibility(true, true);
		VisionConeComponent->TranslucencySortPriority = 5;
		CampusApplyLoop2TeacherVisionMaterial(VisionConeComponent, CampusLoop2TeacherVisionConeColor, CampusLoop2TeacherVisionConeOpacity);

		if (CampusShouldLogLoop2Teacher())
		{
			UE_LOG(LogTemp, Log, TEXT("Campus Loop2 teacher vision cone loc=%s rot=%s scale=%s length=%.1f halfWidth=%.1f halfHeight=%.1f opacity=%.2f."),
				*VisionConeComponent->GetComponentLocation().ToString(),
				*VisionConeComponent->GetComponentRotation().ToString(),
				*VisionConeComponent->GetComponentScale().ToString(),
				ConeLength,
				ConeHalfWidth,
				ConeHalfHeight,
				CampusLoop2TeacherVisionConeOpacity);
		}
	}

	LogLoop2TeacherState(TEXT("setup"));
	LogLoop2TeacherConeDiagnostics(TEXT("setup"));
	LogLoop2TeacherSelfTest(TEXT("setup"));
	World->GetTimerManager().ClearTimer(TeacherSweepTimerHandle);
	World->GetTimerManager().SetTimer(TeacherSweepTimerHandle, this, &UCampusLoop1RuntimeSubsystem::UpdateLoop2TeacherSweep, 0.02f, true);
	bLoop2TeacherVisionActive = true;
}

void UCampusLoop1RuntimeSubsystem::EnsureHallwayPreviewTeacher()
{
	UWorld* World = GetWorld();
	if (!CampusIsHallwayMap(World))
	{
		return;
	}

	AActor* PreviewTeacher = FindActorByName(World, CampusHallwayPreviewTeacherActorName);
	if (!PreviewTeacher)
	{
		return;
	}

	LoopTeacherActor = PreviewTeacher;
	EnsureHallwayTeacherTrapDoor();
	HallwayTeacherPatrolBaseLocation = LoopTeacherActor->GetActorLocation();
	TeacherBaseRotation = LoopTeacherActor->GetActorRotation();
	LoopTeacherActor->SetActorHiddenInGame(false);
	LoopTeacherActor->SetActorEnableCollision(true);
	LoopTeacherActor->SetActorScale3D(CampusLoop2TeacherScale);

	USkeletalMeshComponent* MeshComponent = LoopTeacherActor->FindComponentByClass<USkeletalMeshComponent>();
	if (!MeshComponent)
	{
		return;
	}

	if (USkeletalMesh* TeacherMesh = LoadObject<USkeletalMesh>(nullptr, CampusLoop2TeacherMeshPath))
	{
		MeshComponent->SetSkeletalMesh(TeacherMesh);
	}

	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetGenerateOverlapEvents(false);
	MeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	if (UAnimSequence* LookAroundAnimation = LoadObject<UAnimSequence>(nullptr, CampusLoop2TeacherLookAroundAnimPath))
	{
		MeshComponent->PlayAnimation(LookAroundAnimation, true);
		MeshComponent->SetPlayRate(CampusLoop2TeacherLookAroundPlayRate);
	}

	LoopTeacherVisionPivot = EnsureLoop2TeacherVisionPivot();
	UpdateLoop2TeacherVisionPivotTransform(TEXT("hallway-preview"));

	LoopTeacherVisionDetector = LoopTeacherActor->FindComponentByClass<UCampusVisionDetectorComponent>();
	if (!LoopTeacherVisionDetector)
	{
		LoopTeacherVisionDetector = NewObject<UCampusVisionDetectorComponent>(LoopTeacherActor, TEXT("Loop2TeacherVisionDetector"));
		LoopTeacherVisionDetector->bAutoStart = false;
		LoopTeacherVisionDetector->RegisterComponent();
		LoopTeacherActor->AddInstanceComponent(LoopTeacherVisionDetector);
	}

	if (LoopTeacherVisionDetector)
	{
		LoopTeacherVisionDetector->DetectionDistance = CampusLoop2TeacherDetectionDistance;
		LoopTeacherVisionDetector->HorizontalAngleDegrees = CampusLoop2TeacherHorizontalAngle;
		LoopTeacherVisionDetector->VerticalAngleDegrees = CampusLoop2TeacherVerticalAngle;
		LoopTeacherVisionDetector->VisionOriginComponent = LoopTeacherVisionPivot;
		LoopTeacherVisionDetector->EyeHeightOffset = LoopTeacherVisionPivot ? 0.0f : CampusLoop2TeacherEyeHeightOffset;
		LoopTeacherVisionDetector->DetectionInterval = CampusLoop2TeacherDetectionInterval;
		LoopTeacherVisionDetector->bRequireLineOfSight = true;
		LoopTeacherVisionDetector->TraceChannel = ECC_Visibility;
		LoopTeacherVisionDetector->bUseTargetEyePointOnly = false;
		LoopTeacherVisionDetector->CrouchedEyePointLowerAmount = 28.0f;
		LoopTeacherVisionDetector->CrouchedBodySampleHeightAlpha = 0.16f;
		LoopTeacherVisionDetector->OnTargetSpotted.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetSpotted);
		LoopTeacherVisionDetector->OnTargetLost.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetLost);
		LoopTeacherVisionDetector->OnTargetSpotted.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetSpotted);
		LoopTeacherVisionDetector->OnTargetLost.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetLost);
	}

	if (!LoopTeacherVisionBeam)
	{
		LoopTeacherVisionBeam = NewObject<USpotLightComponent>(LoopTeacherActor, TEXT("Loop2TeacherVisionBeam"));
		LoopTeacherVisionBeam->SetupAttachment(LoopTeacherVisionPivot ? LoopTeacherVisionPivot.Get() : LoopTeacherActor->GetRootComponent());
		LoopTeacherVisionBeam->RegisterComponent();
		LoopTeacherActor->AddInstanceComponent(LoopTeacherVisionBeam);
	}

	if (LoopTeacherVisionBeam)
	{
		if (LoopTeacherVisionPivot)
		{
			LoopTeacherVisionBeam->AttachToComponent(LoopTeacherVisionPivot, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
		LoopTeacherVisionBeam->SetRelativeLocation(FVector::ZeroVector);
		LoopTeacherVisionBeam->SetRelativeRotation(CampusLoop2TeacherVisionBeamRelativeRotation);
		LoopTeacherVisionBeam->SetMobility(EComponentMobility::Movable);
		LoopTeacherVisionBeam->SetLightColor(CampusLoop2DangerLightColor);
		LoopTeacherVisionBeam->SetIntensity(13500.0f);
		LoopTeacherVisionBeam->SetAttenuationRadius(CampusLoop2TeacherDetectionDistance);
		LoopTeacherVisionBeam->SetInnerConeAngle(FMath::Max(10.0f, CampusLoop2TeacherHorizontalAngle * 0.34f));
		LoopTeacherVisionBeam->SetOuterConeAngle(CampusLoop2TeacherHorizontalAngle * 0.5f);
		LoopTeacherVisionBeam->SetVolumetricScatteringIntensity(95.0f);
		LoopTeacherVisionBeam->SetCastShadows(true);
		LoopTeacherVisionBeam->SetVisibility(true, true);
	}

	if (UProceduralMeshComponent* VisionConeComponent = CampusEnsureLoop2TeacherVisionConeComponent(LoopTeacherActor, LoopTeacherVisionPivot))
	{
		if (LoopTeacherVisionPivot)
		{
			VisionConeComponent->AttachToComponent(LoopTeacherVisionPivot, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}

		CampusBuildLoop2TeacherVisionConeMesh(VisionConeComponent);
		VisionConeComponent->SetMobility(EComponentMobility::Movable);
		VisionConeComponent->SetRelativeLocation(FVector::ZeroVector);
		VisionConeComponent->SetRelativeRotation(FRotator::ZeroRotator);
		VisionConeComponent->SetRelativeScale3D(FVector::OneVector);
		VisionConeComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		VisionConeComponent->SetGenerateOverlapEvents(false);
		VisionConeComponent->SetCastShadow(false);
		VisionConeComponent->SetHiddenInGame(false, true);
		VisionConeComponent->SetVisibility(true, true);
		VisionConeComponent->TranslucencySortPriority = 5;
		CampusApplyLoop2TeacherVisionMaterial(VisionConeComponent, CampusLoop2TeacherVisionConeColor, CampusLoop2TeacherVisionConeOpacity);
	}

	if (LoopTeacherVisionDetector)
	{
		LoopTeacherVisionDetector->StopDetection();
	}
	if (LoopTeacherVisionBeam)
	{
		LoopTeacherVisionBeam->SetVisibility(false, true);
	}
	if (UProceduralMeshComponent* VisionConeComponent = CampusFindLoop2TeacherVisionConeComponent(LoopTeacherActor))
	{
		VisionConeComponent->SetVisibility(false, true);
	}

	World->GetTimerManager().ClearTimer(HallwayTeacherTrapTriggerTimerHandle);
	World->GetTimerManager().SetTimer(HallwayTeacherTrapTriggerTimerHandle, this, &UCampusLoop1RuntimeSubsystem::UpdateHallwayTeacherTrapVision, 0.05f, true);
	World->GetTimerManager().ClearTimer(TeacherSweepTimerHandle);
	World->GetTimerManager().SetTimer(TeacherSweepTimerHandle, this, &UCampusLoop1RuntimeSubsystem::UpdateLoop2TeacherSweep, 0.02f, true);
	bHallwayTeacherTrapActive = false;
	bHallwayTeacherTrapLatched = false;
	bLoop2TeacherVisionActive = true;
}

UCampusDoorComponent* UCampusLoop1RuntimeSubsystem::EnsureHallwayTeacherTrapDoor()
{
	UWorld* World = GetWorld();
	if (!CampusIsHallwayMap(World))
	{
		return nullptr;
	}

	if (!HallwayTeacherTrapDoorActor)
	{
		HallwayTeacherTrapDoorActor = FindActorByNameOrLabel(World, CampusHallwayTeacherTrapDoorActorLabel);
	}

	if (!HallwayTeacherTrapDoorActor)
	{
		HallwayTeacherTrapDoorComponent = nullptr;
		return nullptr;
	}

	HallwayTeacherTrapDoorComponent = HallwayTeacherTrapDoorActor->FindComponentByClass<UCampusDoorComponent>();
	if (!HallwayTeacherTrapDoorComponent)
	{
		HallwayTeacherTrapDoorComponent = NewObject<UCampusDoorComponent>(HallwayTeacherTrapDoorActor, TEXT("HallwayTeacherTrapDoorComponent"));
		HallwayTeacherTrapDoorComponent->bAutoBindInteractable = false;
		HallwayTeacherTrapDoorComponent->RegisterComponent();
		HallwayTeacherTrapDoorActor->AddInstanceComponent(HallwayTeacherTrapDoorComponent);
	}

	if (HallwayTeacherTrapDoorComponent)
	{
		HallwayTeacherTrapDoorComponent->RequiredItemId = NAME_None;
		HallwayTeacherTrapDoorComponent->bConsumeRequiredItem = false;
		HallwayTeacherTrapDoorComponent->bDisableCollisionOnOpen = false;
		HallwayTeacherTrapDoorComponent->bAnimateOwnerOnOpen = true;
		HallwayTeacherTrapDoorComponent->OpenYawDegrees = 100.0f;
		HallwayTeacherTrapDoorComponent->bUseMeshBoundsAsOpenPivot = true;
		HallwayTeacherTrapDoorComponent->BoundsOpenPivotSide = 1.0f;
		HallwayTeacherTrapDoorComponent->OpenTravelDelaySeconds = 0.12f;
		HallwayTeacherTrapDoorComponent->TravelLevelName = NAME_None;
	}

	return HallwayTeacherTrapDoorComponent;
}

void UCampusLoop1RuntimeSubsystem::DisableLoop2TeacherVision()
{
	StopLoop2EarringSound();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TeacherResetTimerHandle);
		World->GetTimerManager().ClearTimer(TeacherSweepTimerHandle);
		World->GetTimerManager().ClearTimer(HallwayTeacherTrapTriggerTimerHandle);
	}

	if (LoopTeacherVisionDetector)
	{
		LoopTeacherVisionDetector->StopDetection();
		LoopTeacherVisionDetector->OnTargetSpotted.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetSpotted);
		LoopTeacherVisionDetector->OnTargetLost.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetLost);
	}

	if (LoopTeacherVisionBeam)
	{
		LoopTeacherVisionBeam->SetVisibility(false, true);
	}

	if (UProceduralMeshComponent* VisionConeComponent = CampusFindLoop2TeacherVisionConeComponent(LoopTeacherActor))
	{
		VisionConeComponent->SetVisibility(false, true);
	}

	if (LoopTeacherActor)
	{
		LoopTeacherActor->SetActorRotation(TeacherBaseRotation);
		if (LoopTeacherActor->GetName().Contains(CampusLoop2TeacherActorName) || LoopTeacherActor->GetActorNameOrLabel().Contains(CampusLoop2TeacherActorName))
		{
			LoopTeacherActor->SetActorHiddenInGame(true);
			LoopTeacherActor->SetActorEnableCollision(false);
		}
	}

	if (LoopTeacherVisionPivot)
	{
		LoopTeacherVisionPivot->SetRelativeRotation(CampusLoop2TeacherVisionBaseRelativeRotation());
	}

	ResetTeacherSuspicionState();
	ResetLoop2TeacherTransformDiagnostics();
	bHallwayTeacherTrapActive = false;
	bHallwayTeacherTrapLatched = false;
	bTeacherCurrentlySeesPlayer = false;
	bTeacherResetQueued = false;
	bLoop2TeacherVisionActive = false;
}

void UCampusLoop1RuntimeSubsystem::ResetTeacherSuspicionState()
{
	TeacherSuspicion = 0.0f;
	LastTeacherSuspicionUpdateTime = 0.0f;
	TeacherResetQueuedTime = 0.0f;
}

void UCampusLoop1RuntimeSubsystem::CleanupHallwayLoop2TeacherActor()
{
	UWorld* World = GetWorld();
	if (!CampusIsHallwayMap(World))
	{
		return;
	}

	if (LoopTeacherVisionDetector)
	{
		LoopTeacherVisionDetector->StopDetection();
		LoopTeacherVisionDetector->OnTargetSpotted.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetSpotted);
		LoopTeacherVisionDetector->OnTargetLost.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleTeacherTargetLost);
	}

	if (LoopTeacherVisionBeam)
	{
		LoopTeacherVisionBeam->DestroyComponent();
	}

	if (UProceduralMeshComponent* VisionConeComponent = CampusFindLoop2TeacherVisionConeComponent(LoopTeacherActor))
	{
		VisionConeComponent->DestroyComponent();
	}

	if (LoopTeacherVisionPivot)
	{
		LoopTeacherVisionPivot->DestroyComponent();
	}

	if (AActor* ExistingTeacher = FindLoopTeacherActor())
	{
		ExistingTeacher->Destroy();
	}

	LoopTeacherActor = nullptr;
	LoopTeacherVisionDetector = nullptr;
	LoopTeacherVisionBeam = nullptr;
	LoopTeacherVisionPivot = nullptr;
	ResetTeacherSuspicionState();
	bHallwayTeacherTrapActive = false;
	bHallwayTeacherTrapLatched = false;
	bTeacherCurrentlySeesPlayer = false;
	bTeacherResetQueued = false;
	bLoop2TeacherVisionActive = false;
}

void UCampusLoop1RuntimeSubsystem::UpdateHallwayTeacherTrapVision()
{
	UWorld* World = GetWorld();
	if (!World || !CampusIsHallwayMap(World))
	{
		return;
	}

	if (!LoopTeacherActor)
	{
		return;
	}

	if (bHallwayTeacherTrapLatched)
	{
		return;
	}

	AActor* TriggerActor = FindActorByNameOrLabel(World, CampusHallwayTeacherVisionTriggerActorName);
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	if (!TriggerActor || !PlayerPawn)
	{
		if (bHallwayTeacherTrapActive)
		{
			if (LoopTeacherVisionDetector)
			{
				LoopTeacherVisionDetector->StopDetection();
			}
			if (LoopTeacherVisionBeam)
			{
				LoopTeacherVisionBeam->SetVisibility(false, true);
			}
			if (UProceduralMeshComponent* VisionConeComponent = CampusFindLoop2TeacherVisionConeComponent(LoopTeacherActor))
			{
				VisionConeComponent->SetVisibility(false, true);
			}
			bHallwayTeacherTrapActive = false;
		}
		return;
	}

	bool bShouldActivate = false;
	if (UPrimitiveComponent* TriggerPrimitive = TriggerActor->FindComponentByClass<UPrimitiveComponent>())
	{
		bShouldActivate = TriggerPrimitive->IsOverlappingActor(PlayerPawn);
		if (!bShouldActivate)
		{
			if (const ACharacter* PlayerCharacter = Cast<ACharacter>(PlayerPawn))
			{
				if (const UCapsuleComponent* PlayerCapsule = PlayerCharacter->GetCapsuleComponent())
				{
					bShouldActivate = TriggerPrimitive->IsOverlappingComponent(PlayerCapsule);
				}
			}
		}
	}

	if (!bShouldActivate)
	{
		FBox TriggerBounds(EForceInit::ForceInit);
		if (const UBoxComponent* TriggerBox = TriggerActor->FindComponentByClass<UBoxComponent>())
		{
			const FTransform BoxTransform = TriggerBox->GetComponentTransform();
			const FVector ScaledExtent = TriggerBox->GetScaledBoxExtent();
			TriggerBounds = FBox::BuildAABB(BoxTransform.GetLocation(), ScaledExtent);
		}
		else
		{
			FVector TriggerOrigin = FVector::ZeroVector;
			FVector TriggerExtent = FVector::ZeroVector;
			TriggerActor->GetActorBounds(true, TriggerOrigin, TriggerExtent);
			TriggerBounds = FBox(TriggerOrigin - TriggerExtent, TriggerOrigin + TriggerExtent);
		}

		bShouldActivate = TriggerBounds.IsInsideOrOn(PlayerPawn->GetActorLocation());
	}

	if (bShouldActivate == bHallwayTeacherTrapActive)
	{
		return;
	}

	bHallwayTeacherTrapActive = bShouldActivate;
	if (bShouldActivate)
	{
		TeacherVisionActivatedTime = World->TimeSeconds;
		if (UCampusDoorComponent* TrapDoorComponent = EnsureHallwayTeacherTrapDoor())
		{
			TrapDoorComponent->SetOpen(true);
		}
		if (LoopTeacherVisionDetector)
		{
			LoopTeacherVisionDetector->StartDetection();
		}
		if (LoopTeacherVisionBeam)
		{
			LoopTeacherVisionBeam->SetVisibility(true, true);
		}
		if (UProceduralMeshComponent* VisionConeComponent = CampusFindLoop2TeacherVisionConeComponent(LoopTeacherActor))
		{
			VisionConeComponent->SetVisibility(true, true);
		}
		bHallwayTeacherTrapLatched = true;
	}
	else
	{
		if (LoopTeacherVisionDetector)
		{
			LoopTeacherVisionDetector->StopDetection();
		}
		if (LoopTeacherVisionBeam)
		{
			LoopTeacherVisionBeam->SetVisibility(false, true);
		}
		if (UProceduralMeshComponent* VisionConeComponent = CampusFindLoop2TeacherVisionConeComponent(LoopTeacherActor))
		{
			VisionConeComponent->SetVisibility(false, true);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::EnsureHallwayExitZone()
{
	UWorld* World = GetWorld();
	if (!CampusIsHallwayMap(World))
	{
		return;
	}

	HallwayExitMarkerActor = FindHallwayExitMarkerActor();
	if (!HallwayExitMarkerActor)
	{
		HallwayExitZoneComponent = nullptr;
		return;
	}

	if (!HallwayExitZoneComponent || HallwayExitZoneComponent->GetOwner() != HallwayExitMarkerActor)
	{
		HallwayExitZoneComponent = HallwayExitMarkerActor->FindComponentByClass<UBoxComponent>();
	}

	if (!HallwayExitZoneComponent)
	{
		HallwayExitZoneComponent = NewObject<UBoxComponent>(HallwayExitMarkerActor, TEXT("HallwayExitZone"));
		if (HallwayExitZoneComponent)
		{
			HallwayExitZoneComponent->SetupAttachment(HallwayExitMarkerActor->GetRootComponent());
			HallwayExitZoneComponent->RegisterComponent();
			HallwayExitMarkerActor->AddInstanceComponent(HallwayExitZoneComponent);
		}
	}

	if (!HallwayExitZoneComponent)
	{
		return;
	}

	HallwayExitInteractable = HallwayExitMarkerActor->FindComponentByClass<UCampusInteractableComponent>();
	if (!HallwayExitInteractable)
	{
		HallwayExitInteractable = NewObject<UCampusInteractableComponent>(HallwayExitMarkerActor, TEXT("HallwayExitInteractable"));
		if (HallwayExitInteractable)
		{
			HallwayExitInteractable->RegisterComponent();
			HallwayExitMarkerActor->AddInstanceComponent(HallwayExitInteractable);
		}
	}

	if (HallwayExitInteractable)
	{
		HallwayExitInteractable->OnInteracted.RemoveDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleHallwayExitInteracted);
		HallwayExitInteractable->OnInteracted.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleHallwayExitInteracted);
		HallwayExitInteractable->InteractionText = FText::FromString(TEXT("\u957f\u6309E\u63a8\u95e8\u9003\u79bb"));
		HallwayExitInteractable->bCanInteract = !bHallwayEndingShown;
		HallwayExitInteractable->bRestrictToLoopState = true;
		HallwayExitInteractable->RequiredLoopState = ECampusLoopState::Loop2_StealthChase;
		HallwayExitInteractable->bRequiresHold = true;
		HallwayExitInteractable->HoldDurationSeconds = CampusHallwayExitHoldDurationSeconds;
		HallwayExitInteractable->bRequireDirectTrace = false;
		HallwayExitInteractable->NearbyInteractionRadiusOverride = CampusHallwayExitPromptDistance;
		HallwayExitInteractable->NearbyInteractionPriority = 1000;
	}

	const FVector ZoneHalfExtent(
		FMath::Max(100.0f, CampusHallwayExitPromptDistance * 0.45f),
		FMath::Max(80.0f, CampusHallwayExitPromptDistance * 0.25f),
		140.0f);
	HallwayExitZoneComponent->SetBoxExtent(ZoneHalfExtent);
	HallwayExitZoneComponent->SetRelativeLocation(FVector::ZeroVector);
	HallwayExitZoneComponent->SetMobility(EComponentMobility::Movable);
	HallwayExitZoneComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HallwayExitZoneComponent->SetCollisionObjectType(ECC_WorldDynamic);
	HallwayExitZoneComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	HallwayExitZoneComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	HallwayExitZoneComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
	HallwayExitZoneComponent->SetGenerateOverlapEvents(false);
	HallwayExitZoneComponent->SetHiddenInGame(true);
	HallwayExitZoneComponent->SetCanEverAffectNavigation(false);
	HallwayExitMarkerActor->SetActorHiddenInGame(true);
	HallwayExitMarkerActor->SetActorEnableCollision(true);
	HallwayExitMarkerActor->Tags.AddUnique(FName(CampusHallwayExitMarkerActorName));
}

void UCampusLoop1RuntimeSubsystem::RestartHallwayStealthChase()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	StopActiveChaser();
	DisableLoop2TeacherVision();
	StopLoop2EarringSound();
	if (!CampusShouldPlayLoop2HallwayBgm())
	{
		StopLoop2Bgm();
	}
	bLoop2BreakSoundPlayed = false;
	UGameplayStatics::OpenLevel(this, CampusLoop2HallwayLevelName);
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2TeacherSweep()
{
	if (!LoopTeacherActor)
	{
		DisableLoop2TeacherVision();
		return;
	}

	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	if (!LoopSubsystem || !LoopSubsystem->IsInLoopState(ECampusLoopState::Loop2_StealthChase))
	{
		if (CampusIsHallwayMap(World)
			&& LoopTeacherActor
			&& (LoopTeacherActor->GetName().Contains(CampusHallwayPreviewTeacherActorName)
				|| LoopTeacherActor->GetActorNameOrLabel().Contains(CampusHallwayPreviewTeacherActorName)))
		{
			return;
		}

		DisableLoop2TeacherVision();
		return;
	}

	const float DeltaTime = FMath::Clamp(World ? World->GetDeltaSeconds() : 0.02f, 0.0f, CampusLoop2TeacherMaxPatrolDeltaTime);
	if (CampusShouldLogLoop2Teacher())
	{
		const float CurrentTime = World ? World->TimeSeconds : 0.0f;
		const FVector CurrentStartLocation = LoopTeacherActor->GetActorLocation();
		const FRotator CurrentStartRotation = LoopTeacherActor->GetActorRotation();
		if (LastTeacherSweepFrameCounter != GFrameCounter)
		{
			LastTeacherSweepFrameCounter = GFrameCounter;
			TeacherSweepFrameStartLocation = CurrentStartLocation;
			TeacherSweepsThisFrame = 0;
		}
		++TeacherSweepsThisFrame;
		if (bHasLastTeacherSweepEndTransform)
		{
			const float TimeGap = FMath::Max(CurrentTime - LastTeacherSweepEndTime, 0.0f);
			const float LocationGap = FVector::Dist(CurrentStartLocation, LastTeacherSweepEndLocation);
			const float LocationGap2D = FVector::Dist2D(CurrentStartLocation, LastTeacherSweepEndLocation);
			const float ExpectedMaxGap = CampusLoop2TeacherTeleportSlack;
			const float YawGap = FMath::Abs(FMath::FindDeltaAngleDegrees(LastTeacherSweepEndRotation.Yaw, CurrentStartRotation.Yaw));
			const bool bTeleportBetweenTicks = LocationGap > ExpectedMaxGap;
			const bool bRotationJumpBetweenTicks = YawGap > 45.0f && TimeGap < 0.25f;
			if (bTeleportBetweenTicks || bRotationJumpBetweenTicks)
			{
				UE_LOG(LogTemp, Error, TEXT("Campus TeacherDiag teleportBetweenTicks=%d rotationJumpBetweenTicks=%d lastEnd=%s lastEndRot=%s currentStart=%s currentStartRot=%s gap=%.2f gap2D=%.2f expectedMax=%.2f yawGap=%.1f timeGap=%.3f."),
					bTeleportBetweenTicks,
					bRotationJumpBetweenTicks,
					*LastTeacherSweepEndLocation.ToString(),
					*LastTeacherSweepEndRotation.ToString(),
					*CurrentStartLocation.ToString(),
					*CurrentStartRotation.ToString(),
					LocationGap,
					LocationGap2D,
					ExpectedMaxGap,
					YawGap,
					TimeGap);
			}
		}
	}
	if (LastTeacherProcessedFrameCounter == GFrameCounter)
	{
		if (CampusShouldLogLoop2Teacher())
		{
			UE_LOG(LogTemp, Verbose, TEXT("Campus TeacherDiag skippedDuplicateSweep frame=%llu."),
				static_cast<unsigned long long>(GFrameCounter));
		}
		return;
	}
	LastTeacherProcessedFrameCounter = GFrameCounter;
	UpdateLoop2TeacherPatrol(DeltaTime);
	UpdateLoop2TeacherVisionPivotTransform(TEXT("sweep"));
	DrawLoop2TeacherDebugAxes();
	const float TimeSinceTeacherVisionActivated = World ? World->TimeSeconds - TeacherVisionActivatedTime : 0.0f;
	if (!bTeacherDebugScreenshotRequested
		&& CampusShouldAutoScreenshotLoop2Teacher()
		&& TimeSinceTeacherVisionActivated >= CampusLoop2TeacherDebugScreenshotDelay)
	{
		bTeacherDebugScreenshotRequested = true;
		if (CampusShouldUseLoop2TeacherSideScreenshot())
		{
			PrepareLoop2TeacherDebugSideScreenshot();
		}
		const FString ScreenshotPath = FPaths::ProjectSavedDir() / (CampusShouldUseLoop2TeacherSideScreenshot()
			? TEXT("Screenshots/TeacherLoop2SideVision.png")
			: TEXT("Screenshots/TeacherLoop2DebugAxes.png"));
		FScreenshotRequest::RequestScreenshot(ScreenshotPath, false, false);
		UE_LOG(LogTemp, Warning, TEXT("Campus TeacherSelfTest requested screenshot=%s."), *ScreenshotPath);
	}
	UpdateLoop2TeacherSuspicion(DeltaTime);
	if (CampusShouldLogLoop2Teacher())
	{
		const float CurrentTime = World ? World->TimeSeconds : 0.0f;
		const FVector CurrentEndLocation = LoopTeacherActor->GetActorLocation();
		const FRotator CurrentEndRotation = LoopTeacherActor->GetActorRotation();
		const float ProducedMove = bHasLastTeacherSweepEndTransform ? FVector::Dist(CurrentEndLocation, LastTeacherSweepEndLocation) : 0.0f;
		const float ProducedYawDelta = bHasLastTeacherSweepEndTransform ? FMath::Abs(FMath::FindDeltaAngleDegrees(LastTeacherSweepEndRotation.Yaw, CurrentEndRotation.Yaw)) : 0.0f;
		const float SameFrameMove = FVector::Dist(CurrentEndLocation, TeacherSweepFrameStartLocation);
		const float ExpectedSameFrameMove = CampusLoop2TeacherTeleportSlack;
		const bool bPositionJumpSameFrame = TeacherSweepsThisFrame > 1 && SameFrameMove > ExpectedSameFrameMove;
		const bool bSweepProducedRotationJump = ProducedYawDelta > 45.0f;
		if (bPositionJumpSameFrame || bSweepProducedRotationJump)
		{
			UE_LOG(LogTemp, Error, TEXT("Campus TeacherDiag positionJumpSameFrame=%d sweepProducedRotationJump=%d visionDirectionJump=%d frame=%llu sweepsThisFrame=%d frameStart=%s currentEnd=%s sameFrameMove=%.2f expectedFrameMax=%.2f previousEnd=%s producedMove=%.2f previousRot=%s currentRot=%s producedYawDelta=%.1f."),
				bPositionJumpSameFrame,
				bSweepProducedRotationJump,
				bSweepProducedRotationJump,
				static_cast<unsigned long long>(GFrameCounter),
				TeacherSweepsThisFrame,
				*TeacherSweepFrameStartLocation.ToString(),
				*CurrentEndLocation.ToString(),
				SameFrameMove,
				ExpectedSameFrameMove,
				*LastTeacherSweepEndLocation.ToString(),
				ProducedMove,
				*LastTeacherSweepEndRotation.ToString(),
				*CurrentEndRotation.ToString(),
				ProducedYawDelta);
		}
		LastTeacherSweepEndLocation = CurrentEndLocation;
		LastTeacherSweepEndRotation = CurrentEndRotation;
		LastTeacherSweepEndTime = CurrentTime;
		bHasLastTeacherSweepEndTransform = true;
		LogLoop2TeacherConeDiagnostics(TEXT("sweep"));
		LogLoop2TeacherSelfTest(TEXT("sweep"));
	}
	if (bTeacherResetQueued && World && World->TimeSeconds - TeacherResetQueuedTime >= CampusLoop2TeacherResetDelaySeconds + 0.05f)
	{
		ResetPlayerFromTeacherVision();
		return;
	}
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2TeacherSuspicion(float DeltaTime)
{
	(void)DeltaTime;
	if (bTeacherResetQueued)
	{
		return;
	}

	if (IsHallwayTeacherThreatContext() && bHallwayEndingShown)
	{
		bTeacherCurrentlySeesPlayer = false;
		ResetTeacherSuspicionState();
		StopLoop2EarringSound();
		UpdateLoop2BgmLayer2();
		return;
	}

	const UWorld* World = GetWorld();
	const float CurrentTime = World ? World->TimeSeconds : 0.0f;
	if (LastTeacherSuspicionUpdateTime <= 0.0f || LastTeacherSuspicionUpdateTime > CurrentTime)
	{
		LastTeacherSuspicionUpdateTime = CurrentTime;
	}
	const float SuspicionDeltaTime = FMath::Clamp(CurrentTime - LastTeacherSuspicionUpdateTime, 0.0f, 0.25f);
	LastTeacherSuspicionUpdateTime = CurrentTime;
	if (CurrentTime - TeacherVisionActivatedTime < CampusLoop2TeacherInitialGraceSeconds)
	{
		ResetTeacherSuspicionState();
		LastTeacherSuspicionUpdateTime = CurrentTime;
		StopLoop2EarringSound();
		return;
	}

	if (IsHallwayTeacherThreatContext())
	{
		bTeacherCurrentlySeesPlayer = IsHallwayTeacherSeeingPlayer();
	}
	else
	{
		bTeacherCurrentlySeesPlayer = LoopTeacherVisionDetector && LoopTeacherVisionDetector->GetVisibleTarget() != nullptr;
	}

	const float SuspicionGainMultiplier = IsHallwayTeacherThreatContext() ? CampusHallwayTeacherSuspicionGainMultiplier : 1.0f;
	const float ChangeRate = bTeacherCurrentlySeesPlayer
		? CampusLoop2TeacherSuspicionGainPerSecond * SuspicionGainMultiplier
		: -CampusLoop2TeacherSuspicionLossPerSecond;
	TeacherSuspicion = FMath::Clamp(TeacherSuspicion + ChangeRate * SuspicionDeltaTime, 0.0f, 1.0f);
	UpdateLoop2EarringSound();
	UpdateLoop2BgmLayer2();
	if (TeacherSuspicion < 1.0f)
	{
		return;
	}

	bTeacherResetQueued = true;
	TeacherResetQueuedTime = CurrentTime;
	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
	{
		if (APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager)
		{
			CameraManager->StartCameraFade(0.0f, 0.85f, 0.18f, CampusLoop2DangerLightColor, false, true);
		}
	}

	if (UWorld* MutableWorld = GetWorld())
	{
		if (CampusLoop2TeacherResetDelaySeconds <= 0.0f)
		{
			ResetPlayerFromTeacherVision();
		}
		else
		{
			MutableWorld->GetTimerManager().SetTimer(TeacherResetTimerHandle, this, &UCampusLoop1RuntimeSubsystem::ResetPlayerFromTeacherVision, CampusLoop2TeacherResetDelaySeconds, false);
		}
	}
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2TeacherPatrol(float DeltaTime)
{
	if (!LoopTeacherActor || DeltaTime <= 0.0f)
	{
		return;
	}

	const FVector CurrentLocation = LoopTeacherActor->GetActorLocation();
	const FVector FixedRootLocation = CampusIsHallwayMap(GetWorld())
		? HallwayTeacherPatrolBaseLocation
		: CampusLoop2TeacherRootLocationFromFootPoint(CampusLoop2TeacherLocation);
	if (!CurrentLocation.Equals(FixedRootLocation, 0.5f))
	{
		LoopTeacherActor->SetActorLocation(FixedRootLocation, false, nullptr, ETeleportType::TeleportPhysics);
	}

	const FRotator CurrentRotation = LoopTeacherActor->GetActorRotation();
	const float BaseYaw = TeacherBaseRotation.Yaw;
	const float TargetYaw = BaseYaw + (bTeacherPatrolMovingForward ? CampusLoop2TeacherSweepHalfAngleDegrees : -CampusLoop2TeacherSweepHalfAngleDegrees);
	const float NextYaw = FMath::FixedTurn(CurrentRotation.Yaw, TargetYaw, CampusLoop2TeacherTurnSpeedDegreesPerSecond * DeltaTime);
	LoopTeacherActor->SetActorRotation(FRotator(0.0f, NextYaw, 0.0f));
	const float RemainingYaw = FMath::Abs(FMath::FindDeltaAngleDegrees(NextYaw, TargetYaw));
	if (RemainingYaw <= CampusLoop2TeacherSweepAngleToleranceDegrees)
	{
		bTeacherPatrolMovingForward = !bTeacherPatrolMovingForward;
		LogLoop2TeacherState(TEXT("sweep-turn"));
	}

	if (CampusShouldLogLoop2Teacher())
	{
		UWorld* World = GetWorld();
		const float CurrentTime = World ? World->TimeSeconds : 0.0f;
		if (CurrentTime - LastTeacherDiagnosticsLogTime >= CampusLoop2TeacherDiagnosticsInterval)
		{
			LastTeacherDiagnosticsLogTime = CurrentTime;
			const USkeletalMeshComponent* MeshComponent = LoopTeacherActor->FindComponentByClass<USkeletalMeshComponent>();
			const FVector ActorForward = LoopTeacherActor->GetActorForwardVector();
			const FVector MeshForward = MeshComponent ? MeshComponent->GetForwardVector() : FVector::ZeroVector;
			const FVector VisionForward = LoopTeacherVisionPivot ? LoopTeacherVisionPivot->GetForwardVector() : ActorForward;
			const FVector BeamForward = CampusLoop2TeacherBeamVisualForward(LoopTeacherVisionBeam);
			const FVector VisionLocation = LoopTeacherVisionPivot ? LoopTeacherVisionPivot->GetComponentLocation() : FVector::ZeroVector;
			const float AngleActorMesh = CampusHorizontalAngleBetween(ActorForward, MeshForward);
			const float AngleActorVision = CampusHorizontalAngleBetween(ActorForward, VisionForward);
			const float AngleVisionBeam = CampusHorizontalAngleBetween(VisionForward, BeamForward);
			const bool bOrientationMismatch = AngleActorMesh > CampusLoop2TeacherOrientationMismatchDegrees
				|| AngleActorVision > CampusLoop2TeacherOrientationMismatchDegrees
				|| AngleVisionBeam > CampusLoop2TeacherConeMismatchDegrees;
			const bool bConeMismatch = LoopTeacherVisionBeam && FMath::Abs(LoopTeacherVisionBeam->OuterConeAngle * 2.0f - CampusLoop2TeacherHorizontalAngle) > CampusLoop2TeacherConeMismatchDegrees;
			UE_LOG(LogTemp, Warning, TEXT("Campus TeacherDiag sweep loc=%s baseYaw=%.1f currentYaw=%.1f targetYaw=%.1f nextYaw=%.1f remainingYaw=%.1f halfAngle=%.1f turnSpeed=%.1f turningRight=%d orientationMismatch=%d visualConeMismatch=%d actorF=%s meshF=%s visionF=%s beamF=%s angleActorMesh=%.1f angleActorVision=%.1f angleVisionBeam=%.1f detectorH=%.1f detectorV=%.1f beamOuter=%.1f beamRadius=%.1f visionLoc=%s."),
				*LoopTeacherActor->GetActorLocation().ToString(),
				BaseYaw,
				CurrentRotation.Yaw,
				TargetYaw,
				NextYaw,
				RemainingYaw,
				CampusLoop2TeacherSweepHalfAngleDegrees,
				CampusLoop2TeacherTurnSpeedDegreesPerSecond,
				bTeacherPatrolMovingForward,
				bOrientationMismatch,
				bConeMismatch,
				*ActorForward.ToString(),
				*MeshForward.ToString(),
				*VisionForward.ToString(),
				*BeamForward.ToString(),
				AngleActorMesh,
				AngleActorVision,
				AngleVisionBeam,
				CampusLoop2TeacherHorizontalAngle,
				CampusLoop2TeacherVerticalAngle,
				LoopTeacherVisionBeam ? LoopTeacherVisionBeam->OuterConeAngle : -1.0f,
				LoopTeacherVisionBeam ? LoopTeacherVisionBeam->AttenuationRadius : -1.0f,
				*VisionLocation.ToString());
		}
	}
}

void UCampusLoop1RuntimeSubsystem::UpdateLoop2TeacherVisionPivotTransform(const TCHAR* Context)
{
	if (!LoopTeacherActor || !LoopTeacherVisionPivot)
	{
		return;
	}

	const USkeletalMeshComponent* MeshComponent = LoopTeacherActor->FindComponentByClass<USkeletalMeshComponent>();
	FTransform HeadReferenceTransform = FTransform::Identity;
	FName HeadReferenceName(NAME_None);
	const bool bHasHeadReference = CampusFindTeacherReferenceTransform(MeshComponent, HeadReferenceTransform, HeadReferenceName);

	const FVector ActorForwardFlat = FVector(LoopTeacherActor->GetActorForwardVector().X, LoopTeacherActor->GetActorForwardVector().Y, 0.0f).GetSafeNormal();
	const FVector GameplayForward = ActorForwardFlat.IsNearlyZero() ? FVector::ForwardVector : ActorForwardFlat;
	const bool bPivotAttachedToHead = bHasHeadReference
		&& MeshComponent
		&& LoopTeacherVisionPivot->GetAttachParent() == MeshComponent
		&& LoopTeacherVisionPivot->GetAttachSocketName() == HeadReferenceName;
	const FVector HeadForward = bHasHeadReference
		? HeadReferenceTransform.GetRotation().GetForwardVector().GetSafeNormal()
		: FVector::ZeroVector;
	const FVector DesiredForward = bHasHeadReference && !HeadForward.IsNearlyZero() ? HeadForward : GameplayForward;
	const FVector EyeBaseLocation = bHasHeadReference
		? HeadReferenceTransform.GetLocation()
		: CampusLoop2TeacherStableEyeLocation(LoopTeacherActor);
	const FVector DesiredLocation = EyeBaseLocation + DesiredForward * CampusLoop2TeacherFaceVisionForwardOffset;
	const FRotator DesiredRotation = bHasHeadReference
		? (CampusLoop2TeacherVisionRelativeRotation() * HeadReferenceTransform.GetRotation()).Rotator()
		: FRotator(CampusLoop2TeacherVisionBaseRelativeRotation().Pitch, GameplayForward.Rotation().Yaw, 0.0f);

	const FVector OldLocation = LoopTeacherVisionPivot->GetComponentLocation();
	const FRotator OldRotation = LoopTeacherVisionPivot->GetComponentRotation();
	if (bPivotAttachedToHead)
	{
		LoopTeacherVisionPivot->SetRelativeLocation(FVector(CampusLoop2TeacherFaceVisionForwardOffset, 0.0f, 0.0f));
		LoopTeacherVisionPivot->SetRelativeRotation(CampusLoop2TeacherVisionBaseRelativeRotation());
	}
	else
	{
		LoopTeacherVisionPivot->SetWorldLocationAndRotation(DesiredLocation, DesiredRotation, false, nullptr, ETeleportType::None);
	}

	if (LoopTeacherVisionBeam)
	{
		LoopTeacherVisionBeam->SetRelativeLocation(FVector::ZeroVector);
		LoopTeacherVisionBeam->SetRelativeRotation(CampusLoop2TeacherVisionBeamRelativeRotation);
	}

	if (CampusShouldLogLoop2Teacher())
	{
		const float MoveDistance = FVector::Dist(OldLocation, DesiredLocation);
		const float YawDelta = FMath::Abs(FMath::FindDeltaAngleDegrees(OldRotation.Yaw, DesiredRotation.Yaw));
		const float ForwardAngle = CampusHorizontalAngleBetween(LoopTeacherVisionPivot->GetForwardVector(), DesiredForward);
		const FVector BeamVisualForward = CampusLoop2TeacherBeamVisualForward(LoopTeacherVisionBeam);
		const float BeamAngle = LoopTeacherVisionBeam ? CampusHorizontalAngleBetween(BeamVisualForward, DesiredForward) : 999.0f;
		const bool bOriginWrong = FVector::Dist(LoopTeacherVisionPivot->GetComponentLocation(), DesiredLocation) > 2.0f;
		const float HeadSocketOffset = bHasHeadReference ? FVector::Dist(HeadReferenceTransform.GetLocation(), LoopTeacherVisionPivot->GetComponentLocation()) : -1.0f;
		const bool bDirectionWrong = ForwardAngle > CampusLoop2TeacherGameplayDirectionMismatchDegrees
			|| BeamAngle > CampusLoop2TeacherGameplayDirectionMismatchDegrees;
		UE_LOG(LogTemp, Warning, TEXT("Campus TeacherDiag pivotSync context=%s originWrong=%d directionWrong=%d headSocketSuspicious=%d headRef=%s hasHeadRef=%d headSocketOffset=%.1f oldLoc=%s newLoc=%s move=%.2f oldRot=%s newRot=%s yawDelta=%.1f desiredForward=%s gameplayForward=%s pivotF=%s beamF=%s forwardAngle=%.1f beamAngle=%.1f."),
			Context ? Context : TEXT("None"),
			bOriginWrong,
			bDirectionWrong,
			bHasHeadReference && HeadSocketOffset > 8.0f,
			*HeadReferenceName.ToString(),
			bHasHeadReference,
			HeadSocketOffset,
			*OldLocation.ToString(),
			*LoopTeacherVisionPivot->GetComponentLocation().ToString(),
			MoveDistance,
			*OldRotation.ToString(),
			*LoopTeacherVisionPivot->GetComponentRotation().ToString(),
			YawDelta,
			*DesiredForward.ToString(),
			*GameplayForward.ToString(),
			*LoopTeacherVisionPivot->GetForwardVector().ToString(),
			LoopTeacherVisionBeam ? *BeamVisualForward.ToString() : TEXT("None"),
			ForwardAngle,
			BeamAngle);
	}
}

void UCampusLoop1RuntimeSubsystem::PrepareLoop2TeacherDebugSideScreenshot()
{
	UWorld* World = GetWorld();
	if (!World || !LoopTeacherActor || !LoopTeacherVisionPivot)
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0);
	if (!PlayerController)
	{
		return;
	}

	const FName CameraName(TEXT("Loop2TeacherSideVisionDebugCamera"));
	ACameraActor* DebugCamera = Cast<ACameraActor>(FindActorByName(World, *CameraName.ToString()));
	if (!DebugCamera)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Name = CameraName;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		DebugCamera = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
	}

	if (!DebugCamera)
	{
		return;
	}

	const FVector PivotLocation = LoopTeacherVisionPivot->GetComponentLocation();
	const FVector VisionForward = LoopTeacherVisionPivot->GetForwardVector().GetSafeNormal();
	const FVector VisionRight = LoopTeacherVisionPivot->GetRightVector().GetSafeNormal();
	const FVector SafeForward = VisionForward.IsNearlyZero() ? LoopTeacherActor->GetActorForwardVector().GetSafeNormal() : VisionForward;
	const FVector SafeRight = VisionRight.IsNearlyZero() ? LoopTeacherActor->GetActorRightVector().GetSafeNormal() : VisionRight;
	const FVector LookAtLocation = PivotLocation + SafeForward * 140.0f + FVector(0.0f, 0.0f, -8.0f);
	const FVector CameraLocation = PivotLocation - SafeRight * 210.0f - SafeForward * 40.0f + FVector(0.0f, 0.0f, 90.0f);
	DebugCamera->SetActorLocationAndRotation(CameraLocation, CampusRuntimeLookAtView(CameraLocation, LookAtLocation));
	if (UCameraComponent* CameraComponent = DebugCamera->GetCameraComponent())
	{
		CameraComponent->SetFieldOfView(86.0f);
	}

	PlayerController->SetViewTargetWithBlend(DebugCamera, 0.0f);
	World->GetTimerManager().ClearTimer(TeacherDebugCameraRestoreTimerHandle);
	World->GetTimerManager().SetTimer(TeacherDebugCameraRestoreTimerHandle, this, &UCampusLoop1RuntimeSubsystem::RestoreLoop2TeacherDebugSideScreenshotCamera, 0.75f, false);
	UE_LOG(LogTemp, Warning, TEXT("Campus TeacherDiag sideScreenshotCamera loc=%s rot=%s lookAt=%s pivot=%s forward=%s."),
		*CameraLocation.ToString(),
		*DebugCamera->GetActorRotation().ToString(),
		*LookAtLocation.ToString(),
		*PivotLocation.ToString(),
		*SafeForward.ToString());
}

void UCampusLoop1RuntimeSubsystem::RestoreLoop2TeacherDebugSideScreenshotCamera()
{
	RestorePlayerCameraView();
}

void UCampusLoop1RuntimeSubsystem::LogLoop2TeacherState(const TCHAR* Context, AActor* TargetActor) const
{
	if (!CampusShouldLogLoop2Teacher() || !LoopTeacherActor)
	{
		return;
	}

	const USkeletalMeshComponent* MeshComponent = LoopTeacherActor->FindComponentByClass<USkeletalMeshComponent>();
	const FVector ActorForward = LoopTeacherActor->GetActorForwardVector();
	const FVector MeshForward = MeshComponent ? MeshComponent->GetForwardVector() : FVector::ZeroVector;
	const FVector VisionForward = LoopTeacherVisionPivot ? LoopTeacherVisionPivot->GetForwardVector() : ActorForward;
	const FVector VisionLocation = LoopTeacherVisionPivot ? LoopTeacherVisionPivot->GetComponentLocation() : LoopTeacherActor->GetActorLocation() + FVector(0.0f, 0.0f, CampusLoop2TeacherEyeHeightOffset);
	const FVector BeamForward = CampusLoop2TeacherBeamVisualForward(LoopTeacherVisionBeam);
	const FVector TargetLocation = TargetActor ? TargetActor->GetActorLocation() : FVector::ZeroVector;
	const float TargetHorizontalAngle = TargetActor
		? FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(
			FVector(VisionForward.X, VisionForward.Y, 0.0f).GetSafeNormal(),
			FVector(TargetLocation.X - VisionLocation.X, TargetLocation.Y - VisionLocation.Y, 0.0f).GetSafeNormal()), -1.0f, 1.0f)))
		: -1.0f;

	UE_LOG(LogTemp, Log, TEXT("Campus Loop2 teacher state context=%s actor=%s loc=%s rot=%s actorForward=%s meshRelRot=%s meshForward=%s visionLoc=%s visionRot=%s visionForward=%s beamForward=%s target=%s targetLoc=%s targetHAngle=%.1f suspicion=%.2f sees=%d movingForward=%d."),
		Context ? Context : TEXT("None"),
		*LoopTeacherActor->GetActorNameOrLabel(),
		*LoopTeacherActor->GetActorLocation().ToString(),
		*LoopTeacherActor->GetActorRotation().ToString(),
		*ActorForward.ToString(),
		MeshComponent ? *MeshComponent->GetRelativeRotation().ToString() : TEXT("None"),
		*MeshForward.ToString(),
		*VisionLocation.ToString(),
		LoopTeacherVisionPivot ? *LoopTeacherVisionPivot->GetComponentRotation().ToString() : TEXT("None"),
		*VisionForward.ToString(),
		*BeamForward.ToString(),
		TargetActor ? *TargetActor->GetActorNameOrLabel() : TEXT("None"),
		TargetActor ? *TargetLocation.ToString() : TEXT("None"),
		TargetHorizontalAngle,
		TeacherSuspicion,
		bTeacherCurrentlySeesPlayer,
		bTeacherPatrolMovingForward);
}

void UCampusLoop1RuntimeSubsystem::LogLoop2TeacherConeDiagnostics(const TCHAR* Context, AActor* TargetActor)
{
	if (!CampusShouldLogLoop2Teacher() || !LoopTeacherActor)
	{
		return;
	}

	const USkeletalMeshComponent* MeshComponent = LoopTeacherActor->FindComponentByClass<USkeletalMeshComponent>();
	const FVector ActorForward = LoopTeacherActor->GetActorForwardVector();
	const FVector MeshForward = MeshComponent ? MeshComponent->GetForwardVector() : FVector::ZeroVector;
	const FVector VisionForward = LoopTeacherVisionPivot ? LoopTeacherVisionPivot->GetForwardVector() : ActorForward;
	const FVector VisionRight = LoopTeacherVisionPivot ? LoopTeacherVisionPivot->GetRightVector() : LoopTeacherActor->GetActorRightVector();
	const FVector VisionUp = LoopTeacherVisionPivot ? LoopTeacherVisionPivot->GetUpVector() : LoopTeacherActor->GetActorUpVector();
	const FVector BeamForward = CampusLoop2TeacherBeamVisualForward(LoopTeacherVisionBeam);
	const FVector BeamRight = LoopTeacherVisionBeam ? LoopTeacherVisionBeam->GetRightVector() : FVector::ZeroVector;
	const FVector BeamUp = LoopTeacherVisionBeam ? LoopTeacherVisionBeam->GetUpVector() : FVector::ZeroVector;
	const FVector ActorLocation = LoopTeacherActor->GetActorLocation();
	const FVector VisionLocation = LoopTeacherVisionPivot
		? LoopTeacherVisionPivot->GetComponentLocation()
		: ActorLocation + FVector(0.0f, 0.0f, CampusLoop2TeacherEyeHeightOffset);
	const FVector BeamLocation = LoopTeacherVisionBeam ? LoopTeacherVisionBeam->GetComponentLocation() : FVector::ZeroVector;
	FVector MeshBoundsOrigin = FVector::ZeroVector;
	FVector MeshBoundsExtent = FVector::ZeroVector;
	if (MeshComponent)
	{
		MeshBoundsOrigin = MeshComponent->Bounds.Origin;
		MeshBoundsExtent = MeshComponent->Bounds.BoxExtent;
	}
	const FVector MeshBoundsMin = MeshBoundsOrigin - MeshBoundsExtent;
	const FVector MeshBoundsMax = MeshBoundsOrigin + MeshBoundsExtent;
	const float MeshHeight = MeshBoundsExtent.Z * 2.0f;
	FTransform HeadReferenceTransform = FTransform::Identity;
	FName HeadReferenceName(NAME_None);
	const bool bHasHeadReference = CampusFindTeacherReferenceTransform(MeshComponent, HeadReferenceTransform, HeadReferenceName);
	const FVector StableEyeLocation = CampusLoop2TeacherStableEyeLocation(LoopTeacherActor);
	const FVector HeadReferenceLocation = bHasHeadReference
		? HeadReferenceTransform.GetLocation()
		: StableEyeLocation;
	const FVector HeadReferenceForward = bHasHeadReference
		? HeadReferenceTransform.GetRotation().GetForwardVector().GetSafeNormal()
		: MeshForward.GetSafeNormal();
	const FVector HeadReferenceRight = bHasHeadReference
		? HeadReferenceTransform.GetRotation().GetRightVector().GetSafeNormal()
		: MeshComponent ? MeshComponent->GetRightVector().GetSafeNormal() : FVector::ZeroVector;
	const FVector HeadReferenceUp = bHasHeadReference
		? HeadReferenceTransform.GetRotation().GetUpVector().GetSafeNormal()
		: MeshComponent ? MeshComponent->GetUpVector().GetSafeNormal() : FVector::ZeroVector;
	const FRotator HeadReferenceRotation = bHasHeadReference ? HeadReferenceTransform.GetRotation().Rotator() : MeshComponent ? MeshComponent->GetComponentRotation() : FRotator::ZeroRotator;
	const FRotator PivotRotation = LoopTeacherVisionPivot ? LoopTeacherVisionPivot->GetComponentRotation() : LoopTeacherActor->GetActorRotation();
	const FRotator BeamRotation = LoopTeacherVisionBeam ? LoopTeacherVisionBeam->GetComponentRotation() : FRotator::ZeroRotator;
	const FVector HeadToVision = VisionLocation - HeadReferenceLocation;
	const float VisionOriginHeadDistance = HeadToVision.Size();
	const float VisionOriginHeadDistance2D = FVector::Dist2D(VisionLocation, HeadReferenceLocation);
	const float VisionOriginHeadZDelta = VisionLocation.Z - HeadReferenceLocation.Z;
	const float VisionOriginForwardOffset = HeadReferenceForward.IsNearlyZero() ? 0.0f : FVector::DotProduct(HeadToVision, HeadReferenceForward);
	const FVector GameplayForward = FVector(ActorForward.X, ActorForward.Y, 0.0f).GetSafeNormal();
	const FVector IntendedGameplayEyeLocation = StableEyeLocation + GameplayForward * CampusLoop2TeacherFaceVisionForwardOffset;
	const float GameplayEyeOffsetDistance = FVector::Dist(VisionLocation, IntendedGameplayEyeLocation);
	const float GameplayEyeForwardOffset = GameplayForward.IsNearlyZero() ? 0.0f : FVector::DotProduct(VisionLocation - HeadReferenceLocation, GameplayForward);
	const float GameplayVisionAngle = CampusHorizontalAngleBetween(VisionForward, GameplayForward);
	const float GameplayBeamAngle = CampusHorizontalAngleBetween(BeamForward, GameplayForward);
	const float GameplayVisionRightAngle = CampusHorizontalAngleBetween(VisionRight, GameplayForward);
	const float GameplayVisionUpAngle = CampusHorizontalAngleBetween(VisionUp, GameplayForward);
	const float GameplayBeamRightAngle = CampusHorizontalAngleBetween(BeamRight, GameplayForward);
	const float GameplayBeamUpAngle = CampusHorizontalAngleBetween(BeamUp, GameplayForward);
	const float GameplayHeadForwardAngle = CampusHorizontalAngleBetween(HeadReferenceForward, GameplayForward);
	const float GameplayHeadRightAngle = CampusHorizontalAngleBetween(HeadReferenceRight, GameplayForward);
	const float GameplayHeadUpAngle = CampusHorizontalAngleBetween(HeadReferenceUp, GameplayForward);
	const float VisionHeadForwardAngle = CampusHorizontalAngleBetween(VisionForward, HeadReferenceForward);
	const float BeamHeadForwardAngle = CampusHorizontalAngleBetween(BeamForward, HeadReferenceForward);
	const FVector ExpectedVisionForward = bHasHeadReference && !HeadReferenceForward.IsNearlyZero()
		? HeadReferenceForward
		: GameplayForward;
	const float ExpectedVisionAngle = CampusHorizontalAngleBetween(VisionForward, ExpectedVisionForward);
	const float ExpectedBeamAngle = CampusHorizontalAngleBetween(BeamForward, ExpectedVisionForward);
	const float BeamPivotDistance = LoopTeacherVisionPivot && LoopTeacherVisionBeam ? FVector::Dist(BeamLocation, VisionLocation) : -1.0f;
	const float BeamHeadDistance = LoopTeacherVisionBeam ? FVector::Dist(BeamLocation, HeadReferenceLocation) : -1.0f;
	const float VisionOriginHeightAlpha = MeshHeight > KINDA_SMALL_NUMBER ? (VisionLocation.Z - MeshBoundsMin.Z) / MeshHeight : -1.0f;
	const float VisionStableEyeDistance = FVector::Dist(VisionLocation, StableEyeLocation);
	const bool bHeadSocketSuspicious = false;
	const bool bVisionOriginWrong = !MeshComponent
		|| (bHasHeadReference
			? VisionOriginHeadDistance > FMath::Max(CampusLoop2TeacherFaceVisionForwardOffset + 8.0f, 8.0f)
			: (VisionOriginHeightAlpha < 0.62f || VisionOriginHeightAlpha > 1.08f || VisionStableEyeDistance > 4.0f));
	const bool bVisionDirectionWrong = !bHasHeadReference
		|| ExpectedVisionAngle > CampusLoop2TeacherGameplayDirectionMismatchDegrees
		|| ExpectedBeamAngle > CampusLoop2TeacherGameplayDirectionMismatchDegrees;
	const bool bGameplayConeOriginWrong = !bHasHeadReference
		|| GameplayEyeOffsetDistance > 10.0f
		|| (CampusLoop2TeacherFaceVisionForwardOffset > KINDA_SMALL_NUMBER && GameplayEyeForwardOffset < CampusLoop2TeacherFaceVisionForwardOffset * 0.5f);
	const bool bGameplayConeDirectionWrong = GameplayVisionAngle > CampusLoop2TeacherGameplayDirectionMismatchDegrees
		|| GameplayBeamAngle > CampusLoop2TeacherGameplayDirectionMismatchDegrees;
	const bool bGameplayConeDirectionWrong90 = FMath::Abs(GameplayVisionAngle - 90.0f) <= 18.0f
		|| FMath::Abs(GameplayBeamAngle - 90.0f) <= 18.0f;
	const float AngleActorMesh = CampusHorizontalAngleBetween(ActorForward, MeshForward);
	const float AngleActorVision = CampusHorizontalAngleBetween(ActorForward, VisionForward);
	const float AngleMeshVision = CampusHorizontalAngleBetween(MeshForward, VisionForward);
	const float AngleVisionBeam = CampusHorizontalAngleBetween(VisionForward, BeamForward);
	const float FullAngleVisionBeam = CampusAngleBetween(VisionForward, BeamForward);
	const float BeamOuterAngle = LoopTeacherVisionBeam ? LoopTeacherVisionBeam->OuterConeAngle : -1.0f;
	const float BeamRadius = LoopTeacherVisionBeam ? LoopTeacherVisionBeam->AttenuationRadius : -1.0f;
	const bool bMeshVisionMismatch = AngleMeshVision > CampusLoop2TeacherOrientationMismatchDegrees;
	const bool bOrientationMismatch = AngleActorMesh > CampusLoop2TeacherOrientationMismatchDegrees
		|| AngleActorVision > CampusLoop2TeacherOrientationMismatchDegrees
		|| bMeshVisionMismatch;
	const bool bVisualConeMismatch = !LoopTeacherVisionBeam
		|| !LoopTeacherVisionPivot
		|| AngleVisionBeam > CampusLoop2TeacherConeMismatchDegrees
		|| FullAngleVisionBeam > CampusLoop2TeacherConeMismatchDegrees
		|| FMath::Abs(BeamOuterAngle * 2.0f - CampusLoop2TeacherHorizontalAngle) > CampusLoop2TeacherConeMismatchDegrees
		|| FMath::Abs(BeamRadius - CampusLoop2TeacherDetectionDistance) > 1.0f
		|| FVector::Dist(BeamLocation, VisionLocation) > 1.0f;
	const FVector TargetLocation = TargetActor ? TargetActor->GetActorLocation() : FVector::ZeroVector;
	const float TargetHAngle = TargetActor
		? CampusHorizontalAngleBetween(VisionForward, TargetLocation - VisionLocation)
		: -1.0f;
	const float TargetDistance = TargetActor ? FVector::Dist(TargetLocation, VisionLocation) : -1.0f;
	const UWorld* World = GetWorld();
	const float CurrentTime = World ? World->TimeSeconds : 0.0f;
	const float VisualTimeGap = bHasLastTeacherVisualDiagnostics ? FMath::Max(CurrentTime - LastTeacherVisualDiagnosticsTime, 0.0f) : 0.0f;
	const float HeadMove = bHasLastTeacherVisualDiagnostics ? FVector::Dist(HeadReferenceLocation, LastTeacherHeadLocation) : 0.0f;
	const float PivotMove = bHasLastTeacherVisualDiagnostics ? FVector::Dist(VisionLocation, LastTeacherPivotLocation) : 0.0f;
	const float BeamMove = bHasLastTeacherVisualDiagnostics ? FVector::Dist(BeamLocation, LastTeacherBeamLocation) : 0.0f;
	const float MeshBoundsMove = bHasLastTeacherVisualDiagnostics ? FVector::Dist(MeshBoundsOrigin, LastTeacherMeshBoundsOrigin) : 0.0f;
	const float HeadYawDelta = bHasLastTeacherVisualDiagnostics ? FMath::Abs(FMath::FindDeltaAngleDegrees(LastTeacherHeadRotation.Yaw, HeadReferenceRotation.Yaw)) : 0.0f;
	const float PivotYawDelta = bHasLastTeacherVisualDiagnostics ? FMath::Abs(FMath::FindDeltaAngleDegrees(LastTeacherPivotRotation.Yaw, PivotRotation.Yaw)) : 0.0f;
	const float BeamYawDelta = bHasLastTeacherVisualDiagnostics ? FMath::Abs(FMath::FindDeltaAngleDegrees(LastTeacherBeamRotation.Yaw, BeamRotation.Yaw)) : 0.0f;
	const bool bHeadTeleport = bHasLastTeacherVisualDiagnostics && HeadMove > CampusLoop2TeacherVisualTeleportSlack;
	const bool bPivotTeleport = bHasLastTeacherVisualDiagnostics && PivotMove > CampusLoop2TeacherVisualTeleportSlack;
	const bool bBeamTeleport = bHasLastTeacherVisualDiagnostics && BeamMove > CampusLoop2TeacherVisualTeleportSlack;
	const bool bMeshBoundsTeleport = bHasLastTeacherVisualDiagnostics && MeshBoundsMove > CampusLoop2TeacherVisualTeleportSlack;
	const bool bVisualTeleport = bHeadTeleport || bPivotTeleport || bBeamTeleport || bMeshBoundsTeleport;
	const bool bVisualDirectionJump = bHasLastTeacherVisualDiagnostics && (HeadYawDelta > 35.0f || PivotYawDelta > 35.0f || BeamYawDelta > 35.0f);
	const bool bPivotNotAtBeam = LoopTeacherVisionPivot && LoopTeacherVisionBeam && BeamPivotDistance > 2.0f;

	UE_LOG(LogTemp, Warning, TEXT("Campus TeacherDiag cone context=%s gameplayConeOriginWrong=%d gameplayConeDirectionWrong=%d gameplayConeDirectionWrong90=%d visionOriginWrong=%d visionDirectionWrong=%d headSocketSuspicious=%d visualTeleport=%d headTeleport=%d pivotTeleport=%d beamTeleport=%d meshBoundsTeleport=%d visualDirectionJump=%d pivotNotAtBeam=%d orientationMismatch=%d meshVisionMismatch=%d visualConeMismatch=%d actor=%s actorLoc=%s actorRot=%s meshRelRot=%s meshBoundsOrigin=%s meshBoundsMin=%s meshBoundsMax=%s headRef=%s hasHeadRef=%d headLoc=%s stableEyeLoc=%s headRot=%s headF=%s headR=%s headU=%s intendedEyeLoc=%s gameplayForward=%s pivotLoc=%s pivotRot=%s beamLoc=%s beamRot=%s gameplayEyeOffsetDist=%.1f gameplayEyeForwardOffset=%.1f gameplayVisionAngle=%.1f gameplayVisionRightAngle=%.1f gameplayVisionUpAngle=%.1f gameplayBeamAngle=%.1f gameplayBeamRightAngle=%.1f gameplayBeamUpAngle=%.1f gameplayHeadForwardAngle=%.1f gameplayHeadRightAngle=%.1f gameplayHeadUpAngle=%.1f visualTimeGap=%.3f headMove=%.1f pivotMove=%.1f beamMove=%.1f meshBoundsMove=%.1f headYawDelta=%.1f pivotYawDelta=%.1f beamYawDelta=%.1f beamPivotDistance=%.1f beamHeadDistance=%.1f originHeadDist=%.1f originHeadDist2D=%.1f originHeadZDelta=%.1f originForwardOffset=%.1f stableEyeDist=%.1f originHeightAlpha=%.2f visionHeadAngle=%.1f beamHeadAngle=%.1f actorF=%s meshF=%s visionF=%s visionR=%s visionU=%s beamF=%s beamR=%s beamU=%s angleActorMesh=%.1f angleActorVision=%.1f angleMeshVision=%.1f angleVisionBeam=%.1f fullAngleVisionBeam=%.1f detectorH=%.1f detectorV=%.1f detectorDist=%.1f beamOuter=%.1f beamOuterAsFull=%.1f beamRadius=%.1f target=%s targetDist=%.1f targetHAngle=%.1f."),
		Context ? Context : TEXT("None"),
		bGameplayConeOriginWrong,
		bGameplayConeDirectionWrong,
		bGameplayConeDirectionWrong90,
		bVisionOriginWrong,
		bVisionDirectionWrong,
		bHeadSocketSuspicious,
		bVisualTeleport,
		bHeadTeleport,
		bPivotTeleport,
		bBeamTeleport,
		bMeshBoundsTeleport,
		bVisualDirectionJump,
		bPivotNotAtBeam,
		bOrientationMismatch,
		bMeshVisionMismatch,
		bVisualConeMismatch,
		*LoopTeacherActor->GetActorNameOrLabel(),
		*ActorLocation.ToString(),
		*LoopTeacherActor->GetActorRotation().ToString(),
		MeshComponent ? *MeshComponent->GetRelativeRotation().ToString() : TEXT("None"),
		*MeshBoundsOrigin.ToString(),
		*MeshBoundsMin.ToString(),
		*MeshBoundsMax.ToString(),
		*HeadReferenceName.ToString(),
		bHasHeadReference,
		*HeadReferenceLocation.ToString(),
		*StableEyeLocation.ToString(),
		*HeadReferenceRotation.ToString(),
		*HeadReferenceForward.ToString(),
		*HeadReferenceRight.ToString(),
		*HeadReferenceUp.ToString(),
		*IntendedGameplayEyeLocation.ToString(),
		*GameplayForward.ToString(),
		*VisionLocation.ToString(),
		LoopTeacherVisionPivot ? *PivotRotation.ToString() : TEXT("None"),
		*BeamLocation.ToString(),
		LoopTeacherVisionBeam ? *BeamRotation.ToString() : TEXT("None"),
		GameplayEyeOffsetDistance,
		GameplayEyeForwardOffset,
		GameplayVisionAngle,
		GameplayVisionRightAngle,
		GameplayVisionUpAngle,
		GameplayBeamAngle,
		GameplayBeamRightAngle,
		GameplayBeamUpAngle,
		GameplayHeadForwardAngle,
		GameplayHeadRightAngle,
		GameplayHeadUpAngle,
		VisualTimeGap,
		HeadMove,
		PivotMove,
		BeamMove,
		MeshBoundsMove,
		HeadYawDelta,
		PivotYawDelta,
		BeamYawDelta,
		BeamPivotDistance,
		BeamHeadDistance,
		VisionOriginHeadDistance,
		VisionOriginHeadDistance2D,
		VisionOriginHeadZDelta,
		VisionOriginForwardOffset,
		VisionStableEyeDistance,
		VisionOriginHeightAlpha,
		VisionHeadForwardAngle,
		BeamHeadForwardAngle,
		*ActorForward.ToString(),
		*MeshForward.ToString(),
		*VisionForward.ToString(),
		*VisionRight.ToString(),
		*VisionUp.ToString(),
		*BeamForward.ToString(),
		*BeamRight.ToString(),
		*BeamUp.ToString(),
		AngleActorMesh,
		AngleActorVision,
		AngleMeshVision,
		AngleVisionBeam,
		FullAngleVisionBeam,
		CampusLoop2TeacherHorizontalAngle,
		CampusLoop2TeacherVerticalAngle,
		CampusLoop2TeacherDetectionDistance,
		BeamOuterAngle,
		BeamOuterAngle * 2.0f,
		BeamRadius,
		TargetActor ? *TargetActor->GetActorNameOrLabel() : TEXT("None"),
		TargetDistance,
		TargetHAngle);

	LastTeacherHeadLocation = HeadReferenceLocation;
	LastTeacherPivotLocation = VisionLocation;
	LastTeacherBeamLocation = BeamLocation;
	LastTeacherMeshBoundsOrigin = MeshBoundsOrigin;
	LastTeacherHeadRotation = HeadReferenceRotation;
	LastTeacherPivotRotation = PivotRotation;
	LastTeacherBeamRotation = BeamRotation;
	LastTeacherVisualDiagnosticsTime = CurrentTime;
	bHasLastTeacherVisualDiagnostics = true;
}

void UCampusLoop1RuntimeSubsystem::LogLoop2TeacherSelfTest(const TCHAR* Context)
{
	if (!CampusShouldRunLoop2TeacherSelfTest() || !LoopTeacherActor || !LoopTeacherVisionDetector)
	{
		return;
	}

	const USkeletalMeshComponent* MeshComponent = LoopTeacherActor->FindComponentByClass<USkeletalMeshComponent>();
	FTransform HeadReferenceTransform = FTransform::Identity;
	FName HeadReferenceName(NAME_None);
	const bool bHasHeadReference = CampusFindTeacherReferenceTransform(MeshComponent, HeadReferenceTransform, HeadReferenceName);
	const FVector HeadLocation = bHasHeadReference ? HeadReferenceTransform.GetLocation() : FVector::ZeroVector;
	const FVector HeadForward = bHasHeadReference ? HeadReferenceTransform.GetRotation().GetForwardVector().GetSafeNormal() : FVector::ZeroVector;
	const FVector StableEyeLocation = CampusLoop2TeacherStableEyeLocation(LoopTeacherActor);
	const FVector Origin = LoopTeacherVisionDetector->GetEyeLocation();
	const FVector DetectForward = LoopTeacherVisionDetector->GetVisionForwardVector().GetSafeNormal();
	const FVector BeamForward = CampusLoop2TeacherBeamVisualForward(LoopTeacherVisionBeam);
	const FVector ActorForward = LoopTeacherActor->GetActorForwardVector().GetSafeNormal();
	const FVector MeshForward = MeshComponent ? MeshComponent->GetForwardVector().GetSafeNormal() : FVector::ZeroVector;

	const float ProbeDistance = 320.0f;
	const FVector FrontPoint = Origin + DetectForward * ProbeDistance;
	const FVector BackPoint = Origin - DetectForward * ProbeDistance;
	const FVector VisualPoint = Origin + BeamForward * ProbeDistance;
	const FVector RightOutsidePoint = Origin + (DetectForward.RotateAngleAxis(CampusLoop2TeacherHorizontalAngle * 0.5f + 8.0f, FVector::UpVector)) * ProbeDistance;
	const bool bFrontInside = LoopTeacherVisionDetector->IsPointInsideVisionCone(Origin, FrontPoint);
	const bool bBackInside = LoopTeacherVisionDetector->IsPointInsideVisionCone(Origin, BackPoint);
	const bool bVisualInside = LoopTeacherVisionDetector->IsPointInsideVisionCone(Origin, VisualPoint);
	const bool bRightOutsideInside = LoopTeacherVisionDetector->IsPointInsideVisionCone(Origin, RightOutsidePoint);

	const float HeadOriginDistance = bHasHeadReference ? FVector::Dist(HeadLocation, Origin) : -1.0f;
	const float StableEyeOriginDistance = FVector::Dist(StableEyeLocation, Origin);
	const float HeadStableEyeDistance = bHasHeadReference ? FVector::Dist(HeadLocation, StableEyeLocation) : -1.0f;
	const float BeamOriginDistance = LoopTeacherVisionBeam ? FVector::Dist(LoopTeacherVisionBeam->GetComponentLocation(), Origin) : -1.0f;
	const float BeamDetectAngle = CampusHorizontalAngleBetween(BeamForward, DetectForward);
	const float ActorDetectAngle = CampusHorizontalAngleBetween(ActorForward, DetectForward);
	const float MeshActorAngle = CampusHorizontalAngleBetween(MeshForward, ActorForward);
	const float HeadActorAngle = CampusHorizontalAngleBetween(HeadForward, ActorForward);

	const bool bOriginFail = StableEyeOriginDistance > 4.0f || BeamOriginDistance > 2.0f;
	const bool bDirectionFail = BeamDetectAngle > 5.0f || ActorDetectAngle > 5.0f;
	const bool bConeFail = !bFrontInside || bBackInside || !bVisualInside || bRightOutsideInside;
	const bool bMeshFaceSuspicious = MeshActorAngle > 35.0f || HeadActorAngle > 35.0f || (bHasHeadReference && HeadStableEyeDistance > 55.0f);
	const bool bFail = bOriginFail || bDirectionFail || bConeFail || bMeshFaceSuspicious;

	FString SuggestedFix = TEXT("none");
	if (BeamDetectAngle > 135.0f)
	{
		SuggestedFix = TEXT("beam visual axis appears reversed by about 180 degrees");
	}
	else if (FMath::Abs(BeamDetectAngle - 90.0f) < 20.0f)
	{
		SuggestedFix = TEXT("beam visual axis appears off by about 90 degrees");
	}
	else if (StableEyeOriginDistance > 4.0f)
	{
		SuggestedFix = TEXT("vision origin is not following stable teacher eye point");
	}
	else if (bHasHeadReference && HeadStableEyeDistance > 55.0f)
	{
		SuggestedFix = TEXT("teacher Head socket is far from stable eye point; do not drive vision from this socket");
	}
	else if (MeshActorAngle > 70.0f || HeadActorAngle > 70.0f)
	{
		SuggestedFix = TEXT("teacher mesh/head facing axis is misaligned with actor forward");
	}
	else if (bBackInside)
	{
		SuggestedFix = TEXT("detector cone includes back probe");
	}
	else if (bRightOutsideInside)
	{
		SuggestedFix = TEXT("detector cone wider than configured visual cone");
	}

	UE_LOG(LogTemp, Warning, TEXT("Campus TeacherSelfTest %s context=%s originFail=%d directionFail=%d coneFail=%d meshFaceSuspicious=%d headRef=%s stableEyeLoc=%s headOriginDist=%.1f stableEyeOriginDist=%.1f headStableEyeDist=%.1f beamOriginDist=%.1f beamDetectAngle=%.1f actorDetectAngle=%.1f meshActorAngle=%.1f headActorAngle=%.1f probes(front=%d back=%d visual=%d rightOutside=%d) detectF=%s beamF=%s actorF=%s meshF=%s headF=%s suggested=\"%s\"."),
		bFail ? TEXT("FAIL") : TEXT("PASS"),
		Context ? Context : TEXT("None"),
		bOriginFail,
		bDirectionFail,
		bConeFail,
		bMeshFaceSuspicious,
		*HeadReferenceName.ToString(),
		*StableEyeLocation.ToString(),
		HeadOriginDistance,
		StableEyeOriginDistance,
		HeadStableEyeDistance,
		BeamOriginDistance,
		BeamDetectAngle,
		ActorDetectAngle,
		MeshActorAngle,
		HeadActorAngle,
		bFrontInside,
		bBackInside,
		bVisualInside,
		bRightOutsideInside,
		*DetectForward.ToString(),
		*BeamForward.ToString(),
		*ActorForward.ToString(),
		*MeshForward.ToString(),
		*HeadForward.ToString(),
		*SuggestedFix);
}

void UCampusLoop1RuntimeSubsystem::DrawLoop2TeacherDebugAxes() const
{
	if (!CampusShouldDrawLoop2TeacherVisualAxes() || !LoopTeacherActor)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const USkeletalMeshComponent* MeshComponent = LoopTeacherActor->FindComponentByClass<USkeletalMeshComponent>();
	FTransform HeadReferenceTransform = FTransform::Identity;
	FName HeadReferenceName(NAME_None);
	const bool bHasHeadReference = CampusFindTeacherReferenceTransform(MeshComponent, HeadReferenceTransform, HeadReferenceName);
	const FVector HeadLocation = bHasHeadReference ? HeadReferenceTransform.GetLocation() : LoopTeacherActor->GetActorLocation() + CampusLoop2TeacherEyeRelativeLocation();
	const FVector HeadForward = bHasHeadReference ? HeadReferenceTransform.GetRotation().GetForwardVector().GetSafeNormal() : FVector::ZeroVector;
	const FVector PivotLocation = LoopTeacherVisionPivot ? LoopTeacherVisionPivot->GetComponentLocation() : HeadLocation;
	const FVector DetectForward = LoopTeacherVisionPivot ? LoopTeacherVisionPivot->GetForwardVector().GetSafeNormal() : LoopTeacherActor->GetActorForwardVector().GetSafeNormal();
	const FVector BeamForward = CampusLoop2TeacherBeamVisualForward(LoopTeacherVisionBeam);
	const FVector ActorForward = LoopTeacherActor->GetActorForwardVector().GetSafeNormal();
	const FVector MeshForward = MeshComponent ? MeshComponent->GetForwardVector().GetSafeNormal() : FVector::ZeroVector;
	const float Duration = 0.06f;
	const float Length = 180.0f;

	DrawDebugSphere(World, HeadLocation, 10.0f, 12, FColor::Yellow, false, Duration, 0, 1.5f);
	DrawDebugSphere(World, PivotLocation, 7.0f, 12, FColor::Magenta, false, Duration, 0, 1.5f);
	DrawDebugDirectionalArrow(World, PivotLocation, PivotLocation + DetectForward * Length, 28.0f, FColor::Green, false, Duration, 0, 4.0f);
	DrawDebugDirectionalArrow(World, PivotLocation + FVector(0.0f, 0.0f, 8.0f), PivotLocation + FVector(0.0f, 0.0f, 8.0f) + BeamForward * Length, 28.0f, FColor::Red, false, Duration, 0, 3.0f);
	DrawDebugDirectionalArrow(World, HeadLocation + FVector(0.0f, 0.0f, 16.0f), HeadLocation + FVector(0.0f, 0.0f, 16.0f) + HeadForward * Length, 28.0f, FColor::Blue, false, Duration, 0, 3.0f);
	DrawDebugDirectionalArrow(World, HeadLocation + FVector(0.0f, 0.0f, 26.0f), HeadLocation + FVector(0.0f, 0.0f, 26.0f) + ActorForward * (Length * 0.7f), 22.0f, FColor::Cyan, false, Duration, 0, 2.0f);
	DrawDebugDirectionalArrow(World, HeadLocation + FVector(0.0f, 0.0f, 36.0f), HeadLocation + FVector(0.0f, 0.0f, 36.0f) + MeshForward * (Length * 0.7f), 22.0f, FColor::White, false, Duration, 0, 2.0f);
}

void UCampusLoop1RuntimeSubsystem::ResetLoop2TeacherTransformDiagnostics()
{
	LastTeacherSweepEndLocation = FVector::ZeroVector;
	LastTeacherSweepEndRotation = FRotator::ZeroRotator;
	TeacherSweepFrameStartLocation = FVector::ZeroVector;
	LastTeacherHeadLocation = FVector::ZeroVector;
	LastTeacherPivotLocation = FVector::ZeroVector;
	LastTeacherBeamLocation = FVector::ZeroVector;
	LastTeacherMeshBoundsOrigin = FVector::ZeroVector;
	LastTeacherHeadRotation = FRotator::ZeroRotator;
	LastTeacherPivotRotation = FRotator::ZeroRotator;
	LastTeacherBeamRotation = FRotator::ZeroRotator;
	LastTeacherSweepEndTime = 0.0f;
	LastTeacherVisualDiagnosticsTime = 0.0f;
	LastTeacherSweepFrameCounter = 0;
	LastTeacherProcessedFrameCounter = 0;
	TeacherSweepsThisFrame = 0;
	bHasLastTeacherSweepEndTransform = false;
	bHasLastTeacherVisualDiagnostics = false;
}

AActor* UCampusLoop1RuntimeSubsystem::EnsureLoop2TeacherActor()
{
	if (AActor* ExistingTeacher = FindLoopTeacherActor())
	{
		const bool bHasStableRuntimeRoot = ExistingTeacher->GetRootComponent()
			&& ExistingTeacher->GetRootComponent()->GetFName() == FName(TEXT("Loop2TeacherStableRoot"))
			&& Cast<UCapsuleComponent>(ExistingTeacher->GetRootComponent());
		if (CampusShouldLogLoop2Teacher())
		{
			UE_LOG(LogTemp, Log, TEXT("Campus Loop2 teacher ensure existing actor=%s loc=%s rot=%s stable=%d active=%d."),
				*ExistingTeacher->GetActorNameOrLabel(),
				*ExistingTeacher->GetActorLocation().ToString(),
				*ExistingTeacher->GetActorRotation().ToString(),
				bHasStableRuntimeRoot,
				bLoop2TeacherVisionActive);
		}
		if (!bHasStableRuntimeRoot)
		{
			UE_LOG(LogTemp, Warning, TEXT("Campus Loop2 teacher replacing legacy/unstable actor=%s root=%s."),
				*ExistingTeacher->GetActorNameOrLabel(),
				ExistingTeacher->GetRootComponent() ? *ExistingTeacher->GetRootComponent()->GetName() : TEXT("None"));
			ExistingTeacher->Destroy();
			LoopTeacherActor = nullptr;
			LoopTeacherVisionDetector = nullptr;
			LoopTeacherVisionBeam = nullptr;
			LoopTeacherVisionPivot = nullptr;
		}
		else
		{
			if (!bLoop2TeacherVisionActive)
			{
				if (CampusShouldLogLoop2Teacher())
				{
					UE_LOG(LogTemp, Warning, TEXT("Campus TeacherDiag teleport-source=EnsureExistingInactive before=%s after=%s active=%d."),
						*ExistingTeacher->GetActorLocation().ToString(),
						*CampusLoop2TeacherRootLocationFromFootPoint(CampusLoop2TeacherLocation).ToString(),
						bLoop2TeacherVisionActive);
				}
				ExistingTeacher->SetActorLocationAndRotation(CampusLoop2TeacherRootLocationFromFootPoint(CampusLoop2TeacherLocation), CampusLoop2TeacherInitialRotation(), false, nullptr, ETeleportType::TeleportPhysics);
			}
			ExistingTeacher->SetActorScale3D(CampusLoop2TeacherScale);
			if (UCapsuleComponent* CollisionComponent = Cast<UCapsuleComponent>(ExistingTeacher->GetRootComponent()))
			{
				CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				CollisionComponent->SetCollisionProfileName(TEXT("BlockAllDynamic"));
				CollisionComponent->SetCapsuleRadius(CampusLoop2TeacherCapsuleRadius);
				CollisionComponent->SetCapsuleHalfHeight(CampusLoop2TeacherCapsuleHalfHeight);
				CollisionComponent->SetRelativeLocation(FVector::ZeroVector);
			}
			if (USkeletalMeshComponent* ExistingMeshComponent = ExistingTeacher->FindComponentByClass<USkeletalMeshComponent>())
			{
				ExistingMeshComponent->SetRelativeRotation(CampusLoop2TeacherMeshRelativeRotation);
				ExistingMeshComponent->SetRelativeLocation(FVector(0.0f, 0.0f, -CampusLoop2TeacherCapsuleHalfHeight));
				ExistingMeshComponent->SetUsingAbsoluteLocation(false);
				ExistingMeshComponent->SetUsingAbsoluteRotation(false);
				ExistingMeshComponent->SetUsingAbsoluteScale(false);
				ExistingMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				ExistingMeshComponent->SetGenerateOverlapEvents(false);
				if (UAnimSequence* LookAroundAnimation = LoadObject<UAnimSequence>(nullptr, CampusLoop2TeacherLookAroundAnimPath))
				{
					ExistingMeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
					ExistingMeshComponent->PlayAnimation(LookAroundAnimation, true);
					ExistingMeshComponent->SetPlayRate(CampusLoop2TeacherLookAroundPlayRate);
					UE_LOG(LogTemp, Warning, TEXT("Campus Loop2 teacher existing actor uses stationary look animation because walk animation has large root/bone translation: %s."), CampusLoop2TeacherLookAroundAnimPath);
				}
				else
				{
					UE_LOG(LogTemp, Error, TEXT("Campus Loop2 teacher existing actor failed to load stationary animation: %s."), CampusLoop2TeacherLookAroundAnimPath);
				}
			}
			return ExistingTeacher;
		}
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	USkeletalMesh* TeacherMesh = LoadObject<USkeletalMesh>(nullptr, CampusLoop2TeacherMeshPath);
	if (!TeacherMesh)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Name = FName(CampusLoop2TeacherActorName);
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* TeacherActor = World->SpawnActor<AActor>(AActor::StaticClass(), CampusLoop2TeacherLocation, CampusLoop2TeacherInitialRotation(), SpawnParameters);
	if (!TeacherActor)
	{
		return nullptr;
	}

	UCapsuleComponent* StableRoot = NewObject<UCapsuleComponent>(TeacherActor, TEXT("Loop2TeacherStableRoot"));
	if (StableRoot)
	{
		StableRoot->SetMobility(EComponentMobility::Movable);
		StableRoot->SetCapsuleRadius(CampusLoop2TeacherCapsuleRadius);
		StableRoot->SetCapsuleHalfHeight(CampusLoop2TeacherCapsuleHalfHeight);
		StableRoot->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		StableRoot->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		TeacherActor->SetRootComponent(StableRoot);
		TeacherActor->AddInstanceComponent(StableRoot);
		StableRoot->RegisterComponent();
	}

	USkeletalMeshComponent* MeshComponent = NewObject<USkeletalMeshComponent>(TeacherActor, TEXT("Loop2TeacherMesh"));
	if (MeshComponent)
	{
		MeshComponent->SetMobility(EComponentMobility::Movable);
		MeshComponent->SetupAttachment(TeacherActor->GetRootComponent());
		MeshComponent->SetSkeletalMesh(TeacherMesh);
		MeshComponent->SetRelativeLocation(FVector(0.0f, 0.0f, -CampusLoop2TeacherCapsuleHalfHeight));
		MeshComponent->SetRelativeRotation(CampusLoop2TeacherMeshRelativeRotation);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComponent->SetGenerateOverlapEvents(false);
		TeacherActor->AddInstanceComponent(MeshComponent);
		MeshComponent->RegisterComponent();

		if (UAnimSequence* LookAroundAnimation = LoadObject<UAnimSequence>(nullptr, CampusLoop2TeacherLookAroundAnimPath))
		{
			MeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			MeshComponent->PlayAnimation(LookAroundAnimation, true);
			MeshComponent->SetPlayRate(CampusLoop2TeacherLookAroundPlayRate);
			UE_LOG(LogTemp, Warning, TEXT("Campus Loop2 teacher spawned actor uses stationary look animation because walk animation has large root/bone translation: %s."), CampusLoop2TeacherLookAroundAnimPath);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Campus Loop2 teacher spawned actor failed to load stationary animation: %s."), CampusLoop2TeacherLookAroundAnimPath);
		}
	}

	if (CampusShouldLogLoop2Teacher())
	{
		UE_LOG(LogTemp, Warning, TEXT("Campus TeacherDiag teleport-source=SpawnTeacher before=%s after=%s."),
			*TeacherActor->GetActorLocation().ToString(),
			*CampusLoop2TeacherRootLocationFromFootPoint(CampusLoop2TeacherLocation).ToString());
	}
	TeacherActor->SetActorLocationAndRotation(CampusLoop2TeacherRootLocationFromFootPoint(CampusLoop2TeacherLocation), CampusLoop2TeacherInitialRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	TeacherActor->SetActorScale3D(CampusLoop2TeacherScale);
	return TeacherActor;
}

USceneComponent* UCampusLoop1RuntimeSubsystem::EnsureLoop2TeacherVisionPivot()
{
	if (!LoopTeacherActor)
	{
		return nullptr;
	}

	const FName PivotName(TEXT("Loop2TeacherVisionPivot"));
	USkeletalMeshComponent* MeshComponent = LoopTeacherActor->FindComponentByClass<USkeletalMeshComponent>();
	FTransform HeadReferenceTransform = FTransform::Identity;
	FName HeadReferenceName(NAME_None);
	const bool bHasHeadReference = CampusFindTeacherReferenceTransform(MeshComponent, HeadReferenceTransform, HeadReferenceName);
	USceneComponent* PivotParent = bHasHeadReference && MeshComponent ? MeshComponent : LoopTeacherActor->GetRootComponent();
	const FName PivotSocketName = bHasHeadReference ? HeadReferenceName : NAME_None;

	TArray<USceneComponent*> SceneComponents;
	LoopTeacherActor->GetComponents<USceneComponent>(SceneComponents);
	for (USceneComponent* SceneComponent : SceneComponents)
	{
		if (SceneComponent && SceneComponent->GetFName() == PivotName)
		{
			SceneComponent->SetUsingAbsoluteLocation(false);
			SceneComponent->SetUsingAbsoluteRotation(!bHasHeadReference);
			SceneComponent->SetUsingAbsoluteScale(false);
			if (PivotParent)
			{
				SceneComponent->AttachToComponent(
					PivotParent,
					bHasHeadReference ? FAttachmentTransformRules::SnapToTargetNotIncludingScale : FAttachmentTransformRules::KeepWorldTransform,
					PivotSocketName);
				SceneComponent->SetRelativeLocation(bHasHeadReference
					? FVector(CampusLoop2TeacherFaceVisionForwardOffset, 0.0f, 0.0f)
					: CampusLoop2TeacherEyeRelativeLocation());
				SceneComponent->SetRelativeRotation(bHasHeadReference
					? CampusLoop2TeacherVisionBaseRelativeRotation()
					: FRotator::ZeroRotator);
			}
			LoopTeacherVisionPivot = SceneComponent;
			UpdateLoop2TeacherVisionPivotTransform(TEXT("reuse-pivot"));
			if (CampusShouldLogLoop2Teacher())
			{
				const float HeadSocketOffset = bHasHeadReference ? FVector::Dist(HeadReferenceTransform.GetLocation(), SceneComponent->GetComponentLocation()) : -1.0f;
				UE_LOG(LogTemp, Warning, TEXT("Campus TeacherDiag visionPivotAttachedToHead=%d headRefAvailable=%d headRef=%s headSocketOffset=%.1f parent=%s socket=%s pivotWorld=%s pivotRel=%s pivotRelRot=%s."),
					bHasHeadReference,
					bHasHeadReference,
					*HeadReferenceName.ToString(),
					HeadSocketOffset,
					PivotParent ? *PivotParent->GetName() : TEXT("None"),
					*PivotSocketName.ToString(),
					*SceneComponent->GetComponentLocation().ToString(),
					*SceneComponent->GetRelativeLocation().ToString(),
					*SceneComponent->GetRelativeRotation().ToString());
			}
			return SceneComponent;
		}
	}

	USceneComponent* PivotComponent = NewObject<USceneComponent>(LoopTeacherActor, PivotName);
	PivotComponent->SetMobility(EComponentMobility::Movable);
	PivotComponent->SetUsingAbsoluteLocation(false);
	PivotComponent->SetUsingAbsoluteRotation(!bHasHeadReference);
	PivotComponent->SetUsingAbsoluteScale(false);
	if (PivotParent)
	{
		PivotComponent->SetupAttachment(PivotParent, PivotSocketName);
		PivotComponent->SetRelativeLocation(bHasHeadReference
			? FVector(CampusLoop2TeacherFaceVisionForwardOffset, 0.0f, 0.0f)
			: CampusLoop2TeacherEyeRelativeLocation());
		PivotComponent->SetRelativeRotation(bHasHeadReference
			? CampusLoop2TeacherVisionBaseRelativeRotation()
			: FRotator::ZeroRotator);
	}
	PivotComponent->RegisterComponent();
	LoopTeacherActor->AddInstanceComponent(PivotComponent);
	LoopTeacherVisionPivot = PivotComponent;
	UpdateLoop2TeacherVisionPivotTransform(TEXT("new-pivot"));
	if (CampusShouldLogLoop2Teacher())
	{
		const float HeadSocketOffset = bHasHeadReference ? FVector::Dist(HeadReferenceTransform.GetLocation(), PivotComponent->GetComponentLocation()) : -1.0f;
		UE_LOG(LogTemp, Warning, TEXT("Campus TeacherDiag visionPivotAttachedToHead=%d headRefAvailable=%d headRef=%s headSocketOffset=%.1f parent=%s socket=%s pivotWorld=%s pivotRel=%s pivotRelRot=%s."),
			bHasHeadReference,
			bHasHeadReference,
			*HeadReferenceName.ToString(),
			HeadSocketOffset,
			PivotParent ? *PivotParent->GetName() : TEXT("None"),
			*PivotSocketName.ToString(),
			*PivotComponent->GetComponentLocation().ToString(),
			*PivotComponent->GetRelativeLocation().ToString(),
			*PivotComponent->GetRelativeRotation().ToString());
	}
	return PivotComponent;
}

AActor* UCampusLoop1RuntimeSubsystem::FindLoopTeacherActor() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		const FString ActorName = Actor->GetName();
		const FString ActorLabel = Actor->GetActorNameOrLabel();
		if (ActorName.Equals(CampusLoop2TeacherActorName, ESearchCase::IgnoreCase) || ActorLabel.Equals(CampusLoop2TeacherActorName, ESearchCase::IgnoreCase))
		{
			return Actor;
		}

		if ((ActorName.Contains(TEXT("Loop2")) && ActorName.Contains(TEXT("Teacher"))) || (ActorLabel.Contains(TEXT("Loop2")) && ActorLabel.Contains(TEXT("Teacher"))))
		{
			return Actor;
		}
	}

	return nullptr;
}

AActor* UCampusLoop1RuntimeSubsystem::FindLoop2PlacedKeyActor() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	AActor* MeshFallbackActor = nullptr;
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		const FString ActorName = Actor->GetName();
		const FString ActorLabel = Actor->GetActorNameOrLabel();
		if (ActorName.Equals(CampusLoop2RuntimePlacedKeyActorName, ESearchCase::IgnoreCase) || ActorLabel.Equals(CampusLoop2RuntimePlacedKeyActorName, ESearchCase::IgnoreCase))
		{
			return Actor;
		}

		if (ActorName.Contains(CampusLoop2PlacedKeyLabel) || ActorLabel.Contains(CampusLoop2PlacedKeyLabel))
		{
			return Actor;
		}

		if (!MeshFallbackActor)
		{
			if (const UStaticMeshComponent* StaticMeshComponent = Actor->FindComponentByClass<UStaticMeshComponent>())
			{
				const UStaticMesh* StaticMesh = StaticMeshComponent->GetStaticMesh();
				if (StaticMesh && StaticMesh->GetPathName().Contains(CampusLoop2PlacedKeyLabel))
				{
					MeshFallbackActor = Actor;
				}
			}
		}
	}

	return MeshFallbackActor;
}

AActor* UCampusLoop1RuntimeSubsystem::FindHallwayExitMarkerActor() const
{
	UWorld* World = GetWorld();
	if (!CampusIsHallwayMap(World))
	{
		return nullptr;
	}

	if (AActor* NamedMarker = FindActorByNameOrLabel(World, CampusHallwayExitMarkerActorName))
	{
		return NamedMarker;
	}

	return nullptr;
}

AActor* UCampusLoop1RuntimeSubsystem::SpawnLoop2PlacedKeyActor(UStaticMesh* KeyMesh) const
{
	UWorld* World = GetWorld();
	if (!World || !KeyMesh)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Name = FName(CampusLoop2RuntimePlacedKeyActorName);
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* KeyActor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), CampusLoop2CabinetKeyLocation, CampusLoop2CabinetKeyRotation, SpawnParameters);
	if (!KeyActor)
	{
		return nullptr;
	}

	UStaticMeshComponent* MeshComponent = KeyActor->GetStaticMeshComponent();
	if (MeshComponent)
	{
		MeshComponent->SetMobility(EComponentMobility::Movable);
		MeshComponent->SetStaticMesh(KeyMesh);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		MeshComponent->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
		MeshComponent->SetGenerateOverlapEvents(true);
	}

	KeyActor->Tags.AddUnique(FName(CampusLoop2RuntimePlacedKeyActorName));
	return KeyActor;
}

bool UCampusLoop1RuntimeSubsystem::PlayerHasLoop2Item(FName ItemId) const
{
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	const UCampusInventoryComponent* Inventory = PlayerPawn ? PlayerPawn->FindComponentByClass<UCampusInventoryComponent>() : nullptr;
	return Inventory && Inventory->HasItem(ItemId);
}

void UCampusLoop1RuntimeSubsystem::RefreshLoop2PlacedKeyAvailability()
{
	if (!Loop2PlacedKeyInteractable)
	{
		return;
	}

	const bool bCabinetOpen = Loop2CabinetDoorComponent && Loop2CabinetDoorComponent->bIsOpen;
	Loop2PlacedKeyInteractable->bCanInteract = bCabinetOpen;
	Loop2PlacedKeyInteractable->InteractionText = bCabinetOpen
		? NSLOCTEXT("CampusHorror", "PlacedKeyPickupInteractionTextWhenCabinetOpen", "拾取钥匙")
		: FText::GetEmpty();
	UE_LOG(LogTemp, Warning, TEXT("Campus Loop2 key availability cabinetOpen=%d keyActor=%s hidden=%d canInteract=%d location=%s."),
		bCabinetOpen,
		Loop2PlacedKeyActor ? *Loop2PlacedKeyActor->GetName() : TEXT("None"),
		Loop2PlacedKeyActor ? Loop2PlacedKeyActor->IsHidden() : 1,
		Loop2PlacedKeyInteractable->bCanInteract,
		Loop2PlacedKeyActor ? *Loop2PlacedKeyActor->GetActorLocation().ToString() : TEXT("None"));
}

AActor* UCampusLoop1RuntimeSubsystem::FindLoop2PasswordNoteActor() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		if (Actor->Tags.Contains(FName(CampusLoop2PasswordNoteActorName)))
		{
			return Actor;
		}

		if (Actor->GetName().Equals(CampusLoop2PasswordNoteActorName) || Actor->GetActorNameOrLabel().Equals(CampusLoop2PasswordNoteActorName))
		{
			return Actor;
		}
	}

	return nullptr;
}

AActor* UCampusLoop1RuntimeSubsystem::FindLoop2CabinetDoorActor() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		const FString ActorName = Actor->GetName();
		const FString ActorLabel = Actor->GetActorNameOrLabel();
		if (ActorName.Equals(CampusLoop2CabinetDoorLabel, ESearchCase::IgnoreCase) || ActorLabel.Equals(CampusLoop2CabinetDoorLabel, ESearchCase::IgnoreCase))
		{
			TArray<USceneComponent*> SceneComponents;
			Actor->GetComponents<USceneComponent>(SceneComponents);
			for (USceneComponent* SceneComponent : SceneComponents)
			{
				if (SceneComponent)
				{
					SceneComponent->SetMobility(EComponentMobility::Movable);
				}
			}
			return Actor;
		}
	}

	return nullptr;
}

void UCampusLoop1RuntimeSubsystem::FindLoop2PlacedDoorActors(TArray<AActor*>& OutDoorActors) const
{
	OutDoorActors.Reset();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (!Actor)
		{
			continue;
		}

		const FString ActorName = Actor->GetName();
		const FString ActorLabel = Actor->GetActorNameOrLabel();
		FString MeshName;
		if (const UStaticMeshComponent* StaticMeshComponent = Actor->FindComponentByClass<UStaticMeshComponent>())
		{
			if (const UStaticMesh* StaticMesh = StaticMeshComponent->GetStaticMesh())
			{
				MeshName = StaticMesh->GetName();
			}
		}

		for (const TCHAR* DoorLabel : CampusLoop2DoorLabels)
		{
			if (ActorName.Contains(DoorLabel) || ActorLabel.Contains(DoorLabel) || MeshName.Contains(DoorLabel))
			{
				OutDoorActors.AddUnique(Actor);
				break;
			}
		}
	}
}

void UCampusLoop1RuntimeSubsystem::StartHallwayEscape()
{
	UWorld* World = GetWorld();
	APawn* PlayerPawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!World || !PlayerPawn)
	{
		return;
	}

	if (!bHasCachedPlayerStart)
	{
		CachePlayerStartFromWorld();
	}

	StopActiveChaser();

	const FVector SpawnLocation = PlayerPawn->GetActorLocation() - PlayerPawn->GetActorForwardVector() * 750.0f + FVector(0.0f, 0.0f, 20.0f);
	const FRotator SpawnRotation = (PlayerPawn->GetActorLocation() - SpawnLocation).Rotation();
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ActiveChaser = World->SpawnActor<ACampusChaserCharacter>(ACampusChaserCharacter::StaticClass(), SpawnLocation, SpawnRotation, SpawnParameters);
	if (ActiveChaser)
	{
		ActiveChaser->OnCaughtActor.AddDynamic(this, &UCampusLoop1RuntimeSubsystem::HandleChaserCaught);
		ActiveChaser->StartChasingPlayer();
	}
}

void UCampusLoop1RuntimeSubsystem::PlaceActorVisualBottomAtFloor(AActor* Actor, const FVector& TargetLocation, const FRotator& TargetRotation, const FVector& TargetScale, float FloorZ) const
{
	if (!Actor)
	{
		return;
	}

	Actor->SetActorScale3D(TargetScale);
	Actor->SetActorLocationAndRotation(TargetLocation, TargetRotation, false, nullptr, ETeleportType::TeleportPhysics);

	FBox Bounds(EForceInit::ForceInit);
	TArray<UPrimitiveComponent*> PrimitiveComponents;
	Actor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
	for (const UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (!PrimitiveComponent || !PrimitiveComponent->IsVisible())
		{
			continue;
		}

		Bounds += PrimitiveComponent->Bounds.GetBox();
	}

	if (!Bounds.IsValid)
	{
		return;
	}

	const float BottomOffset = FloorZ - Bounds.Min.Z;
	Actor->AddActorWorldOffset(FVector(0.0f, 0.0f, BottomOffset), false, nullptr, ETeleportType::TeleportPhysics);
}

void UCampusLoop1RuntimeSubsystem::HandleChaserCaught(AActor* CaughtActor)
{
	APawn* PlayerPawn = Cast<APawn>(CaughtActor);
	if (!PlayerPawn)
	{
		PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	}
	if (!PlayerPawn)
	{
		return;
	}

	if (CampusIsHallwayMap(GetWorld()))
	{
		if (bHallwayEndingShown)
		{
			return;
		}

		RestartHallwayStealthChase();
		return;
	}

	StopActiveChaser();
	ResetPlayerToLoopStart();
	RestoreGameInput();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (UGameInstance* GameInstance = World->GetGameInstance())
	{
		if (UCampusLoopStateSubsystem* LoopSubsystem = GameInstance->GetSubsystem<UCampusLoopStateSubsystem>())
		{
			ApplyCurrentWorldState(LoopSubsystem->GetLoopState());
		}
	}
}

void UCampusLoop1RuntimeSubsystem::HandleTeacherTargetSpotted(AActor* TargetActor)
{
	if (!TargetActor || bTeacherResetQueued)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const float CurrentTime = World ? World->TimeSeconds : 0.0f;
	if (CurrentTime - TeacherVisionActivatedTime < CampusLoop2TeacherInitialGraceSeconds)
	{
		return;
	}

	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UCampusLoopStateSubsystem* LoopSubsystem = GameInstance ? GameInstance->GetSubsystem<UCampusLoopStateSubsystem>() : nullptr;
	if (!LoopSubsystem || !LoopSubsystem->IsInLoopState(ECampusLoopState::Loop2_StealthChase))
	{
		return;
	}

	bTeacherCurrentlySeesPlayer = true;
	if (!bLoop2CrouchHintShown)
	{
		if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
		{
			if (ACampusHorrorHUD* CampusHUD = PlayerController->GetHUD<ACampusHorrorHUD>())
			{
				CampusHUD->SetGuideText(FText::FromString(TEXT("按住C键下蹲躲避老师视线")), FLinearColor(0.72f, 0.92f, 1.0f, 1.0f), 5.0f, 1.2f);
			}
		}
		bLoop2CrouchHintShown = true;
	}
	UpdateLoop2BgmLayer2();
	LogLoop2TeacherState(TEXT("spotted"), TargetActor);
}

void UCampusLoop1RuntimeSubsystem::HandleTeacherTargetLost(AActor* TargetActor)
{
	if (!bTeacherResetQueued)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(TeacherResetTimerHandle);
		}
	}

	bTeacherCurrentlySeesPlayer = false;
	UpdateLoop2BgmLayer2();
	LogLoop2TeacherState(TEXT("lost"), TargetActor);
}
