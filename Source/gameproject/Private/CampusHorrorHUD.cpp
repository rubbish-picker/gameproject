#include "CampusHorrorHUD.h"

#include "CampusHorrorPlayerCharacter.h"
#include "CampusInventoryComponent.h"
#include "CampusInteractionTraceComponent.h"
#include "CampusLoop1RuntimeSubsystem.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Actor.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/MaterialInterface.h"

ACampusHorrorHUD::ACampusHorrorHUD()
	: bDrawCenterDot(true)
	, CenterDotColor(FLinearColor::White)
	, InteractionTextColor(FLinearColor::White)
	, InteractionKeyColor(FLinearColor(0.08f, 0.07f, 0.05f, 1.0f))
	, InteractionKeyBackgroundColor(FLinearColor(1.0f, 0.92f, 0.68f, 0.92f))
	, InteractionKeyBorderColor(FLinearColor(1.0f, 0.78f, 0.25f, 1.0f))
	, NarrationTextColor(FLinearColor::White)
	, CenterDotSize(4.0f)
	, InteractionTextVerticalOffset(32.0f)
	, InteractionPromptFloatAmplitude(6.0f)
	, InteractionPromptPulseSpeed(4.0f)
	, InventoryPromptLeftMargin(42.0f)
	, InventoryPromptBottomMargin(44.0f)
	, NarrationTextVerticalOffset(120.0f)
	, ActiveNarrationColor(FLinearColor::White)
	, ActiveGuideTextColor(FLinearColor(1.0f, 0.94f, 0.72f, 1.0f))
	, bClassroomKeyIconCaptured(false)
{
}

void ACampusHorrorHUD::ShowNarration(FText Text, float DurationSeconds, FLinearColor Color, float TextScale)
{
	ActiveNarrationText = Text;
	ActiveNarrationColor = Color;
	ActiveNarrationScale = FMath::Max(1.0f, TextScale);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(NarrationTimerHandle);
		if (DurationSeconds > 0.0f)
		{
			World->GetTimerManager().SetTimer(NarrationTimerHandle, this, &ACampusHorrorHUD::HideNarration, DurationSeconds, false);
		}
	}
}

void ACampusHorrorHUD::HideNarration()
{
	ActiveNarrationText = FText::GetEmpty();
	ActiveNarrationScale = 1.0f;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(NarrationTimerHandle);
	}
}

void ACampusHorrorHUD::SetGuideText(FText Text, FLinearColor Color, float VisibleDurationSeconds, float FadeDurationSeconds)
{
	ActiveGuideText = Text;
	ActiveGuideTextColor = Color;
	if (UWorld* World = GetWorld())
	{
		GuideTextStartTimeSeconds = World->GetTimeSeconds();
	}
	else
	{
		GuideTextStartTimeSeconds = -1.0f;
	}
	GuideTextVisibleDurationSeconds = FMath::Max(0.0f, VisibleDurationSeconds);
	GuideTextFadeDurationSeconds = FMath::Max(0.0f, FadeDurationSeconds);
}

void ACampusHorrorHUD::ClearGuideText()
{
	ActiveGuideText = FText::GetEmpty();
	GuideTextStartTimeSeconds = -1.0f;
	GuideTextVisibleDurationSeconds = 0.0f;
	GuideTextFadeDurationSeconds = 0.0f;
}

void ACampusHorrorHUD::CacheInventoryIconFromActor(FName ItemId, AActor* SourceActor)
{
	if (ItemId != FName(TEXT("ClassroomKey")) || !SourceActor)
	{
		return;
	}

	TArray<UMaterialInterface*> Materials;
	FBoxSphereBounds SourceBounds;
	if (UStaticMesh* StaticMesh = FindPreviewStaticMesh(SourceActor, Materials, SourceBounds))
	{
		CaptureClassroomKeyIconFromMesh(StaticMesh, Materials, SourceBounds);
	}
}

void ACampusHorrorHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	DrawTeacherSuspicionScreenEffects();

	const FVector2D Center(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);

	if (bDrawCenterDot)
	{
		DrawRect(CenterDotColor, Center.X - CenterDotSize * 0.5f, Center.Y - CenterDotSize * 0.5f, CenterDotSize, CenterDotSize);
	}

	const APlayerController* OwningPlayerController = GetOwningPlayerController();
	const ACampusHorrorPlayerCharacter* PlayerCharacter = OwningPlayerController ? Cast<ACampusHorrorPlayerCharacter>(OwningPlayerController->GetPawn()) : nullptr;
	const UCampusInteractionTraceComponent* InteractionTrace = PlayerCharacter ? PlayerCharacter->InteractionTrace : nullptr;
	if (InteractionTrace)
	{
		const FText InteractionText = InteractionTrace->GetFocusedInteractionText();
		if (!InteractionText.IsEmpty())
		{
			DrawInteractionPrompt(InteractionText.ToString(), Center);
		}
	}

	DrawInventoryPrompt(PlayerCharacter);
	DrawTeacherSuspicionMeter();
	DrawGuideText();

	if (!ActiveNarrationText.IsEmpty())
	{
		DrawCenteredText(ActiveNarrationText.ToString(), (Canvas->ClipY * 0.5f) - 24.0f, ActiveNarrationColor);
	}
}

void ACampusHorrorHUD::DrawCenteredText(const FString& Text, float Y, const FLinearColor& Color)
{
	if (!Canvas || !GEngine || Text.IsEmpty())
	{
		return;
	}

	UFont* Font = GEngine->GetLargeFont();
	const float TextScale = 2.0f * FMath::Max(1.0f, ActiveNarrationScale);
	float TextWidth = 0.0f;
	float TextHeight = 0.0f;
	GetTextSize(Text, TextWidth, TextHeight, Font, TextScale);
	DrawText(Text, Color, (Canvas->ClipX - TextWidth) * 0.5f, Y - (TextHeight * 0.5f), Font, TextScale);
}

void ACampusHorrorHUD::DrawGuideText()
{
	if (!Canvas || !GEngine || ActiveGuideText.IsEmpty())
	{
		return;
	}

	float GuideAlpha = 1.0f;
	if (const UWorld* World = GetWorld())
	{
		if (GuideTextStartTimeSeconds >= 0.0f && GuideTextFadeDurationSeconds > 0.0f)
		{
			const float ElapsedSeconds = World->GetTimeSeconds() - GuideTextStartTimeSeconds;
			if (ElapsedSeconds >= GuideTextVisibleDurationSeconds)
			{
				const float FadeElapsedSeconds = ElapsedSeconds - GuideTextVisibleDurationSeconds;
				if (FadeElapsedSeconds >= GuideTextFadeDurationSeconds)
				{
					ClearGuideText();
					return;
				}

				GuideAlpha = 1.0f - (FadeElapsedSeconds / GuideTextFadeDurationSeconds);
			}
		}
	}

	const FString Text = ActiveGuideText.ToString();
	UFont* Font = GEngine->GetMediumFont();
	const float TextScale = 1.0f;
	float TextWidth = 0.0f;
	float TextHeight = 0.0f;
	GetTextSize(Text, TextWidth, TextHeight, Font, TextScale);

	const float PaddingX = 16.0f;
	const float PaddingY = 10.0f;
	const float X = 42.0f;
	const float Y = Canvas->ClipY - 132.0f;
	FLinearColor ShadowColor(0.0f, 0.0f, 0.0f, 0.42f);
	FLinearColor PanelColor(0.02f, 0.018f, 0.016f, 0.50f);
	FLinearColor BorderColor(1.0f, 0.76f, 0.26f, 0.70f);
	FLinearColor TextColor = ActiveGuideTextColor;
	ShadowColor.A *= GuideAlpha;
	PanelColor.A *= GuideAlpha;
	BorderColor.A *= GuideAlpha;
	TextColor.A *= GuideAlpha;

	DrawRect(ShadowColor, X + 3.0f, Y + 4.0f, TextWidth + PaddingX * 2.0f, TextHeight + PaddingY * 2.0f);
	DrawRect(BorderColor, X - 1.0f, Y - 1.0f, TextWidth + PaddingX * 2.0f + 2.0f, TextHeight + PaddingY * 2.0f + 2.0f);
	DrawRect(PanelColor, X, Y, TextWidth + PaddingX * 2.0f, TextHeight + PaddingY * 2.0f);
	DrawText(Text, ShadowColor, X + PaddingX + 2.0f, Y + PaddingY + 2.0f, Font, TextScale);
	DrawText(Text, TextColor, X + PaddingX, Y + PaddingY, Font, TextScale);
}

void ACampusHorrorHUD::DrawInteractionPrompt(const FString& Text, const FVector2D& Center)
{
	if (!Canvas || !GEngine || Text.IsEmpty())
	{
		return;
	}

	UWorld* World = GetWorld();
	const float TimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	const float Pulse = (FMath::Sin(TimeSeconds * InteractionPromptPulseSpeed) + 1.0f) * 0.5f;
	const float FloatOffset = FMath::Sin(TimeSeconds * InteractionPromptPulseSpeed * 0.7f) * InteractionPromptFloatAmplitude;
	const float Alpha = FMath::Lerp(0.78f, 1.0f, Pulse);
	const float KeyScale = FMath::Lerp(1.18f, 1.30f, Pulse);
	const float TextScale = 1.16f;

	UFont* KeyFont = GEngine->GetLargeFont();
	UFont* TextFont = GEngine->GetMediumFont();

	const FString KeyText(TEXT("E"));
	float KeyTextWidth = 0.0f;
	float KeyTextHeight = 0.0f;
	GetTextSize(KeyText, KeyTextWidth, KeyTextHeight, KeyFont, KeyScale);

	float InteractionTextWidth = 0.0f;
	float InteractionTextHeight = 0.0f;
	GetTextSize(Text, InteractionTextWidth, InteractionTextHeight, TextFont, TextScale);

	const float KeySize = 48.0f * KeyScale;
	const float Gap = 16.0f;
	const float TotalWidth = KeySize + Gap + InteractionTextWidth;
	const float StartX = Center.X - TotalWidth * 0.5f;
	const float BaseY = Center.Y + InteractionTextVerticalOffset + FloatOffset;
	const float KeyX = StartX;
	const float KeyY = BaseY - KeySize * 0.5f;
	const float TextX = StartX + KeySize + Gap;
	const float TextY = BaseY - InteractionTextHeight * 0.5f;

	FLinearColor ShadowColor(0.0f, 0.0f, 0.0f, 0.36f * Alpha);
	FLinearColor BorderColor = InteractionKeyBorderColor;
	FLinearColor BackgroundColor = InteractionKeyBackgroundColor;
	FLinearColor KeyColor = InteractionKeyColor;
	FLinearColor TextColor = InteractionTextColor;
	BorderColor.A *= Alpha;
	BackgroundColor.A *= Alpha;
	KeyColor.A *= Alpha;
	TextColor.A *= Alpha;

	DrawRect(ShadowColor, KeyX + 3.0f, KeyY + 4.0f, KeySize, KeySize);
	DrawRect(BorderColor, KeyX - 2.0f, KeyY - 2.0f, KeySize + 4.0f, KeySize + 4.0f);
	DrawRect(BackgroundColor, KeyX, KeyY, KeySize, KeySize);
	DrawText(KeyText, KeyColor, KeyX + (KeySize - KeyTextWidth) * 0.5f, KeyY + (KeySize - KeyTextHeight) * 0.5f - 1.0f, KeyFont, KeyScale);

	DrawText(Text, ShadowColor, TextX + 2.0f, TextY + 2.0f, TextFont, TextScale);
	DrawText(Text, TextColor, TextX, TextY, TextFont, TextScale);
}

void ACampusHorrorHUD::DrawTeacherSuspicionMeter()
{
	if (!Canvas)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const UCampusLoop1RuntimeSubsystem* LoopRuntime = World ? World->GetSubsystem<UCampusLoop1RuntimeSubsystem>() : nullptr;
	if (!LoopRuntime || !LoopRuntime->ShouldShowTeacherSuspicionUI())
	{
		return;
	}

	const float Ratio = LoopRuntime->GetTeacherSuspicionRatio();
	const float PanelSize = 76.0f;
	const float MarginX = 38.0f;
	const float MarginY = 34.0f;
	const float X = Canvas->ClipX - MarginX - PanelSize;
	const float Y = MarginY;
	const float Pulse = World ? (FMath::Sin(World->GetTimeSeconds() * 7.0f) + 1.0f) * 0.5f : 0.0f;

	const FLinearColor ShadowColor(0.0f, 0.0f, 0.0f, 0.42f);
	const FLinearColor PanelColor(0.025f, 0.018f, 0.02f, 0.58f);
	const FLinearColor TrackColor(0.55f, 0.72f, 0.86f, 0.26f);
	const FLinearColor FillColor = FLinearColor::LerpUsingHSV(FLinearColor(0.44f, 0.85f, 1.0f, 0.92f), FLinearColor(1.0f, 0.04f, 0.02f, 1.0f), Ratio);
	FLinearColor EyeColor = FLinearColor::LerpUsingHSV(FLinearColor(0.72f, 0.9f, 1.0f, 0.84f), FLinearColor(1.0f, 0.18f, 0.08f, 1.0f), Ratio);
	EyeColor.A = FMath::Lerp(0.72f, 1.0f, FMath::Max(Ratio, Pulse * Ratio));

	DrawRect(ShadowColor, X + 4.0f, Y + 5.0f, PanelSize, PanelSize);
	DrawRect(PanelColor, X, Y, PanelSize, PanelSize);
	DrawRingProgress(X + PanelSize * 0.5f, Y + PanelSize * 0.5f, 32.0f, Ratio, TrackColor, FillColor);
	const float EyeScale = (34.0f / 32.0f) * FMath::Lerp(0.95f, 1.12f, FMath::Max(Ratio, Pulse * Ratio));
	const float EyeSize = 32.0f * EyeScale;
	DrawEyeIcon(X + PanelSize * 0.5f - EyeSize * 0.5f, Y + PanelSize * 0.5f - EyeSize * 0.5f, EyeScale, EyeColor);
}

void ACampusHorrorHUD::DrawTeacherSuspicionScreenEffects()
{
	if (!Canvas)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const UCampusLoop1RuntimeSubsystem* LoopRuntime = World ? World->GetSubsystem<UCampusLoop1RuntimeSubsystem>() : nullptr;
	if (!LoopRuntime || !LoopRuntime->ShouldShowTeacherSuspicionUI())
	{
		return;
	}

	const float Ratio = LoopRuntime->GetTeacherSuspicionRatio();
	if (Ratio <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float Pulse = World ? (FMath::Sin(World->GetTimeSeconds() * 10.0f) + 1.0f) * 0.5f : 0.0f;
	const float Tension = FMath::Pow(Ratio, 0.72f);
	const float DeathFlashInput = FMath::Clamp((Ratio - 0.94f) / 0.06f, 0.0f, 1.0f);
	const float DeathFlash = DeathFlashInput * DeathFlashInput * (3.0f - 2.0f * DeathFlashInput);
	const float FullAlpha = FMath::Clamp(0.035f + Tension * 0.46f + DeathFlash * 0.25f, 0.0f, 0.78f);

	DrawRect(FLinearColor(0.72f, 0.0f, 0.0f, FullAlpha), 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);
}

void ACampusHorrorHUD::DrawInventoryPrompt(const ACampusHorrorPlayerCharacter* PlayerCharacter)
{
	if (!Canvas || !GEngine || !PlayerCharacter || !PlayerCharacter->Inventory)
	{
		return;
	}

	struct FInventoryPromptRow
	{
		FName ItemId;
		FString Label;
		FLinearColor IconColor;
	};

	TArray<FInventoryPromptRow> Rows;
	if (PlayerCharacter->Inventory->HasItem(FName(TEXT("PasswordNote"))))
	{
		Rows.Add({ FName(TEXT("PasswordNote")), TEXT("写有密码的纸条"), FLinearColor(0.98f, 0.88f, 0.66f, 1.0f) });
	}
	if (PlayerCharacter->Inventory->HasItem(FName(TEXT("ClassroomKey"))))
	{
		Rows.Add({ FName(TEXT("ClassroomKey")), TEXT("教室钥匙"), FLinearColor(1.0f, 0.86f, 0.38f, 1.0f) });
	}

	if (Rows.IsEmpty())
	{
		return;
	}

	UFont* Font = GEngine->GetMediumFont();
	const float TextScale = 1.0f;
	float MaxTextWidth = 0.0f;
	for (const FInventoryPromptRow& Row : Rows)
	{
		float TextWidth = 0.0f;
		float TextHeight = 0.0f;
		GetTextSize(Row.Label, TextWidth, TextHeight, Font, TextScale);
		MaxTextWidth = FMath::Max(MaxTextWidth, TextWidth);
	}

	const float IconSize = 42.0f;
	const float RowHeight = 44.0f;
	const float Gap = 12.0f;
	const float PaddingX = 14.0f;
	const float PaddingY = 8.0f;
	const float RowGap = 6.0f;
	const float PanelWidth = PaddingX * 2.0f + IconSize + Gap + MaxTextWidth;
	const float PanelHeight = PaddingY * 2.0f + Rows.Num() * RowHeight + FMath::Max(0, Rows.Num() - 1) * RowGap;
	const float X = InventoryPromptLeftMargin;
	const float Y = Canvas->ClipY - InventoryPromptBottomMargin - PanelHeight;

	const FLinearColor ShadowColor(0.0f, 0.0f, 0.0f, 0.36f);
	const FLinearColor PanelColor(0.02f, 0.02f, 0.025f, 0.48f);
	const FLinearColor BorderColor(1.0f, 0.78f, 0.26f, 0.75f);
	const FLinearColor TextColor(1.0f, 0.95f, 0.78f, 1.0f);

	DrawRect(ShadowColor, X + 3.0f, Y + 4.0f, PanelWidth, PanelHeight);
	DrawRect(BorderColor, X - 1.0f, Y - 1.0f, PanelWidth + 2.0f, PanelHeight + 2.0f);
	DrawRect(PanelColor, X, Y, PanelWidth, PanelHeight);

	for (int32 RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
	{
		const FInventoryPromptRow& Row = Rows[RowIndex];
		float TextWidth = 0.0f;
		float TextHeight = 0.0f;
		GetTextSize(Row.Label, TextWidth, TextHeight, Font, TextScale);

		const float RowY = Y + PaddingY + RowIndex * (RowHeight + RowGap);
		const float IconX = X + PaddingX;
		const float IconY = RowY + (RowHeight - IconSize) * 0.5f;
		if (Row.ItemId == FName(TEXT("ClassroomKey")))
		{
			DrawInventoryKeyIcon(IconX, IconY, IconSize, Row.IconColor);
		}
		else
		{
			DrawInventoryPaperIcon(IconX, IconY, IconSize, Row.IconColor);
		}

		const float TextX = IconX + IconSize + Gap;
		const float TextY = RowY + (RowHeight - TextHeight) * 0.5f;
		DrawText(Row.Label, ShadowColor, TextX + 2.0f, TextY + 2.0f, Font, TextScale);
		DrawText(Row.Label, TextColor, TextX, TextY, Font, TextScale);
	}
}

void ACampusHorrorHUD::DrawInventoryKeyIcon(float X, float Y, float Size, const FLinearColor& Color)
{
	if (!Canvas)
	{
		return;
	}

	DrawKeyIcon(X, Y, Size / 42.0f, Color);
}

void ACampusHorrorHUD::DrawInventoryPaperIcon(float X, float Y, float Size, const FLinearColor& Color)
{
	if (!Canvas)
	{
		return;
	}

	DrawPaperIcon(X, Y, Size / 42.0f, Color);
}

UTexture* ACampusHorrorHUD::GetClassroomKeyIconTexture() const
{
	if (bClassroomKeyIconCaptured && ClassroomKeyIconRenderTarget)
	{
		return ClassroomKeyIconRenderTarget;
	}

	return ClassroomKeyIconTexture;
}

void ACampusHorrorHUD::EnsureClassroomKeyPreview()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!ClassroomKeyIconRenderTarget)
	{
		ClassroomKeyIconRenderTarget = NewObject<UTextureRenderTarget2D>(this, TEXT("ClassroomKeyIconRenderTarget"));
		ClassroomKeyIconRenderTarget->ClearColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);
		ClassroomKeyIconRenderTarget->InitAutoFormat(256, 256);
		ClassroomKeyIconRenderTarget->UpdateResourceImmediate(true);
	}

	if (!IconPreviewActor)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Name = TEXT("Runtime_ClassroomKeyIconPreview");
		SpawnParameters.ObjectFlags |= RF_Transient;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		IconPreviewActor = World->SpawnActor<AActor>(AActor::StaticClass(), FVector(0.0f, 0.0f, -50000.0f), FRotator::ZeroRotator, SpawnParameters);
		if (IconPreviewActor)
		{
			IconPreviewActor->SetActorEnableCollision(false);
		}
	}

	if (IconPreviewActor && !IconPreviewMeshComponent)
	{
		IconPreviewMeshComponent = NewObject<UStaticMeshComponent>(IconPreviewActor, TEXT("IconPreviewMesh"));
		IconPreviewMeshComponent->SetMobility(EComponentMobility::Movable);
		IconPreviewMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		IconPreviewMeshComponent->SetCastShadow(false);
		IconPreviewMeshComponent->SetVisibility(true, true);
		IconPreviewActor->SetRootComponent(IconPreviewMeshComponent);
		IconPreviewMeshComponent->RegisterComponent();
	}

	if (IconPreviewActor && !IconPreviewCaptureComponent)
	{
		IconPreviewCaptureComponent = NewObject<USceneCaptureComponent2D>(IconPreviewActor, TEXT("IconPreviewCapture"));
		IconPreviewCaptureComponent->SetMobility(EComponentMobility::Movable);
		IconPreviewCaptureComponent->ProjectionType = ECameraProjectionMode::Perspective;
		IconPreviewCaptureComponent->FOVAngle = 28.0f;
		IconPreviewCaptureComponent->CaptureSource = SCS_BaseColor;
		IconPreviewCaptureComponent->TextureTarget = ClassroomKeyIconRenderTarget;
		IconPreviewCaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
		IconPreviewCaptureComponent->ShowOnlyActors.Add(IconPreviewActor);
		IconPreviewCaptureComponent->bCaptureEveryFrame = false;
		IconPreviewCaptureComponent->bCaptureOnMovement = false;
		IconPreviewCaptureComponent->SetupAttachment(IconPreviewActor->GetRootComponent());
		IconPreviewCaptureComponent->RegisterComponent();
	}

	if (IconPreviewActor && !IconPreviewLightComponent)
	{
		IconPreviewLightComponent = NewObject<UPointLightComponent>(IconPreviewActor, TEXT("IconPreviewLight"));
		IconPreviewLightComponent->SetMobility(EComponentMobility::Movable);
		IconPreviewLightComponent->SetIntensity(6000.0f);
		IconPreviewLightComponent->SetAttenuationRadius(320.0f);
		IconPreviewLightComponent->SetLightColor(FLinearColor(1.0f, 0.9f, 0.72f, 1.0f));
		IconPreviewLightComponent->SetupAttachment(IconPreviewActor->GetRootComponent());
		IconPreviewLightComponent->RegisterComponent();
	}
}

void ACampusHorrorHUD::CaptureClassroomKeyIconFromMesh(UStaticMesh* StaticMesh, const TArray<UMaterialInterface*>& Materials, const FBoxSphereBounds& SourceBounds)
{
	if (!StaticMesh)
	{
		return;
	}
	bClassroomKeyIconCaptured = false;

	EnsureClassroomKeyPreview();
	if (!IconPreviewActor || !IconPreviewMeshComponent || !IconPreviewCaptureComponent)
	{
		return;
	}

	IconPreviewMeshComponent->SetStaticMesh(StaticMesh);
	for (int32 MaterialIndex = 0; MaterialIndex < Materials.Num(); ++MaterialIndex)
	{
		if (Materials[MaterialIndex])
		{
			IconPreviewMeshComponent->SetMaterial(MaterialIndex, Materials[MaterialIndex]);
		}
	}

	const FBoxSphereBounds MeshBounds = StaticMesh->GetBounds();
	const FBox MeshBox = StaticMesh->GetBoundingBox();
	const FVector MeshSize = MeshBox.GetSize().GetAbs();
	const float BoundsRadius = FMath::Max(MeshBounds.SphereRadius, 8.0f);
	const FVector PreviewLocation(0.0f, 0.0f, -50000.0f);
	IconPreviewActor->SetActorLocation(PreviewLocation);
	IconPreviewActor->SetActorScale3D(FVector::OneVector);
	IconPreviewMeshComponent->SetRelativeLocation(-MeshBounds.Origin);
	IconPreviewMeshComponent->SetRelativeRotation(FRotator::ZeroRotator);

	const auto AxisValue = [&MeshSize](int32 AxisIndex) -> float
	{
		return AxisIndex == 0 ? MeshSize.X : (AxisIndex == 1 ? MeshSize.Y : MeshSize.Z);
	};
	const auto AxisVector = [](int32 AxisIndex) -> FVector
	{
		return AxisIndex == 0 ? FVector::XAxisVector : (AxisIndex == 1 ? FVector::YAxisVector : FVector::ZAxisVector);
	};

	int32 ThinAxis = 0;
	int32 LongAxis = 0;
	for (int32 AxisIndex = 1; AxisIndex < 3; ++AxisIndex)
	{
		if (AxisValue(AxisIndex) < AxisValue(ThinAxis))
		{
			ThinAxis = AxisIndex;
		}
		if (AxisValue(AxisIndex) > AxisValue(LongAxis))
		{
			LongAxis = AxisIndex;
		}
	}

	int32 UpAxis = 0;
	for (int32 AxisIndex = 0; AxisIndex < 3; ++AxisIndex)
	{
		if (AxisIndex != ThinAxis && AxisIndex != LongAxis)
		{
			UpAxis = AxisIndex;
			break;
		}
	}

	const FVector ViewNormal = AxisVector(ThinAxis);
	const FVector UpVector = AxisVector(UpAxis);
	const FVector CaptureLocation = PreviewLocation + ViewNormal * BoundsRadius * 4.0f;
	const FVector CaptureForward = (PreviewLocation - CaptureLocation).GetSafeNormal();
	IconPreviewCaptureComponent->ProjectionType = ECameraProjectionMode::Orthographic;
	IconPreviewCaptureComponent->OrthoWidth = FMath::Max(AxisValue(LongAxis), AxisValue(UpAxis)) * 1.22f;
	IconPreviewCaptureComponent->SetWorldLocation(CaptureLocation);
	IconPreviewCaptureComponent->SetWorldRotation(FRotationMatrix::MakeFromXZ(CaptureForward, UpVector).Rotator());

	if (IconPreviewLightComponent)
	{
		IconPreviewLightComponent->SetWorldLocation(CaptureLocation + UpVector * BoundsRadius * 0.5f);
	}

	IconPreviewCaptureComponent->CaptureScene();
	bClassroomKeyIconCaptured = true;
}

UStaticMesh* ACampusHorrorHUD::FindPreviewStaticMesh(const AActor* SourceActor, TArray<UMaterialInterface*>& OutMaterials, FBoxSphereBounds& OutBounds) const
{
	if (!SourceActor)
	{
		return nullptr;
	}

	TArray<UStaticMeshComponent*> MeshComponents;
	SourceActor->GetComponents<UStaticMeshComponent>(MeshComponents);

	UStaticMeshComponent* BestComponent = nullptr;
	float BestRadius = 0.0f;
	for (UStaticMeshComponent* MeshComponent : MeshComponents)
	{
		if (!MeshComponent || !MeshComponent->GetStaticMesh())
		{
			continue;
		}

		const float Radius = MeshComponent->Bounds.SphereRadius;
		if (Radius > BestRadius)
		{
			BestRadius = Radius;
			BestComponent = MeshComponent;
		}
	}

	if (!BestComponent)
	{
		return nullptr;
	}

	OutMaterials.Reset();
	const int32 MaterialCount = BestComponent->GetNumMaterials();
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		OutMaterials.Add(BestComponent->GetMaterial(MaterialIndex));
	}

	OutBounds = BestComponent->Bounds;
	return BestComponent->GetStaticMesh();
}

void ACampusHorrorHUD::DrawKeyIcon(float X, float Y, float Scale, const FLinearColor& Color)
{
	if (!Canvas)
	{
		return;
	}

	const float S = Scale;
	const float RingX = X + 4.0f * S;
	const float RingY = Y + 11.0f * S;
	const float RingSize = 18.0f * S;
	const FLinearColor CutoutColor(0.02f, 0.02f, 0.025f, 0.8f);
	const FLinearColor HighlightColor(1.0f, 0.96f, 0.62f, Color.A);
	const FLinearColor ShadowColor(0.38f, 0.22f, 0.04f, Color.A);

	DrawRect(ShadowColor, RingX + 2.0f * S, RingY + 2.0f * S, RingSize, RingSize);
	DrawRect(Color, RingX, RingY, RingSize, RingSize);
	DrawRect(CutoutColor, RingX + 4.0f * S, RingY + 4.0f * S, RingSize - 8.0f * S, RingSize - 8.0f * S);
	DrawRect(HighlightColor, RingX + 2.0f * S, RingY + 2.0f * S, RingSize - 4.0f * S, 3.0f * S);
	DrawRect(ShadowColor, X + 20.0f * S, Y + 22.0f * S, 21.0f * S, 5.0f * S);
	DrawRect(Color, X + 19.0f * S, Y + 19.0f * S, 21.0f * S, 6.0f * S);
	DrawRect(HighlightColor, X + 20.0f * S, Y + 19.0f * S, 18.0f * S, 2.0f * S);
	DrawRect(Color, X + 32.0f * S, Y + 19.0f * S, 5.0f * S, 12.0f * S);
	DrawRect(Color, X + 39.0f * S, Y + 19.0f * S, 4.0f * S, 8.0f * S);
}

void ACampusHorrorHUD::DrawPaperIcon(float X, float Y, float Scale, const FLinearColor& Color)
{
	if (!Canvas)
	{
		return;
	}

	const float S = Scale;
	const FLinearColor ShadowColor(0.24f, 0.15f, 0.07f, Color.A);
	const FLinearColor FoldColor(0.78f, 0.60f, 0.36f, Color.A);
	const FLinearColor LineColor(0.42f, 0.22f, 0.11f, Color.A);
	const FLinearColor InkColor(0.20f, 0.08f, 0.04f, Color.A);

	DrawRect(ShadowColor, X + 7.0f * S, Y + 4.0f * S, 27.0f * S, 34.0f * S);
	DrawRect(Color, X + 5.0f * S, Y + 2.0f * S, 27.0f * S, 34.0f * S);
	DrawRect(FoldColor, X + 24.0f * S, Y + 2.0f * S, 8.0f * S, 8.0f * S);
	DrawRect(ShadowColor, X + 24.0f * S, Y + 10.0f * S, 8.0f * S, 2.0f * S);
	DrawRect(LineColor, X + 10.0f * S, Y + 13.0f * S, 14.0f * S, 2.0f * S);
	DrawRect(LineColor, X + 10.0f * S, Y + 20.0f * S, 17.0f * S, 2.0f * S);
	DrawRect(LineColor, X + 10.0f * S, Y + 27.0f * S, 12.0f * S, 2.0f * S);
	DrawRect(InkColor, X + 25.0f * S, Y + 25.0f * S, 3.0f * S, 3.0f * S);
	DrawRect(InkColor, X + 14.0f * S, Y + 27.0f * S, 3.0f * S, 3.0f * S);
}

void ACampusHorrorHUD::DrawEyeIcon(float X, float Y, float Scale, const FLinearColor& Color)
{
	if (!Canvas)
	{
		return;
	}

	const float S = Scale;
	const FLinearColor ShadowColor(0.0f, 0.0f, 0.0f, 0.38f * Color.A);
	const FLinearColor InnerColor(0.02f, 0.016f, 0.018f, 0.92f);
	const FLinearColor GlintColor(1.0f, 0.92f, 0.74f, 0.82f * Color.A);

	DrawRect(ShadowColor, X + 2.0f * S, Y + 13.0f * S, 28.0f * S, 9.0f * S);
	DrawRect(Color, X + 1.0f * S, Y + 14.0f * S, 30.0f * S, 5.0f * S);
	DrawRect(Color, X + 4.0f * S, Y + 11.0f * S, 24.0f * S, 11.0f * S);
	DrawRect(Color, X + 8.0f * S, Y + 8.0f * S, 16.0f * S, 17.0f * S);
	DrawRect(InnerColor, X + 7.0f * S, Y + 12.0f * S, 18.0f * S, 10.0f * S);
	DrawRect(InnerColor, X + 10.0f * S, Y + 10.0f * S, 12.0f * S, 14.0f * S);
	DrawRect(Color, X + 12.0f * S, Y + 11.0f * S, 8.0f * S, 13.0f * S);
	DrawRect(InnerColor, X + 14.0f * S, Y + 13.0f * S, 4.0f * S, 9.0f * S);
	DrawRect(GlintColor, X + 11.0f * S, Y + 12.0f * S, 4.0f * S, 4.0f * S);
	DrawRect(InnerColor, X + 1.0f * S, Y + 9.0f * S, 5.0f * S, 5.0f * S);
	DrawRect(InnerColor, X + 26.0f * S, Y + 20.0f * S, 5.0f * S, 5.0f * S);
}

void ACampusHorrorHUD::DrawRingProgress(float CenterX, float CenterY, float Radius, float Ratio, const FLinearColor& TrackColor, const FLinearColor& FillColor)
{
	if (!Canvas)
	{
		return;
	}

	const int32 SegmentCount = 40;
	const int32 FilledSegments = FMath::Clamp(FMath::CeilToInt(Ratio * SegmentCount), 0, SegmentCount);
	for (int32 SegmentIndex = 0; SegmentIndex < SegmentCount; ++SegmentIndex)
	{
		const float Angle = -UE_HALF_PI + (static_cast<float>(SegmentIndex) / static_cast<float>(SegmentCount)) * UE_TWO_PI;
		const float SegmentX = CenterX + FMath::Cos(Angle) * Radius;
		const float SegmentY = CenterY + FMath::Sin(Angle) * Radius;
		const FLinearColor SegmentColor = SegmentIndex < FilledSegments ? FillColor : TrackColor;
		const float SegmentSize = SegmentIndex < FilledSegments ? 5.0f : 3.0f;
		DrawRect(SegmentColor, SegmentX - SegmentSize * 0.5f, SegmentY - SegmentSize * 0.5f, SegmentSize, SegmentSize);
	}
}
