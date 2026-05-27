#include "CampusLoop1ExamWidget.h"

#include "CampusLoop1ExamTuningActor.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Input/Reply.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"

namespace
{
constexpr int32 CampusLoop1ButtonCount = 6;
constexpr float CampusLoop1PromptGapSeconds = 1.5f;
constexpr float CampusLoop1ButtonDiameter = 96.0f;
constexpr float CampusLoop1RingThickness = 6.0f;
const TCHAR* CampusLoop1ExamTuningActorName = TEXT("Loop1ExamTuning");

FSlateFontInfo CampusExamFont(int32 Size)
{
	return FCoreStyle::GetDefaultFontStyle("Regular", Size);
}

FLinearColor GetExamButtonColor(int32 ButtonIndex)
{
	static const FLinearColor ButtonColors[] =
	{
		FLinearColor(0.96f, 0.08f, 0.12f, 1.0f),
		FLinearColor(0.08f, 0.62f, 1.0f, 1.0f),
		FLinearColor(0.15f, 0.92f, 0.28f, 1.0f),
		FLinearColor(1.0f, 0.78f, 0.08f, 1.0f),
		FLinearColor(0.92f, 0.28f, 0.84f, 1.0f),
		FLinearColor(0.99f, 0.50f, 0.18f, 1.0f)
	};

	return ButtonColors[FMath::Clamp(ButtonIndex, 0, UE_ARRAY_COUNT(ButtonColors) - 1)];
}

FSlateBrush MakeFilledCircleBrush(const FLinearColor& FillColor)
{
	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
	Brush.TintColor = FSlateColor(FillColor);
	Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
	Brush.OutlineSettings.Width = 0.0f;
	return Brush;
}

FSlateBrush MakeRingCircleBrush(const FLinearColor& RingColor, float Thickness)
{
	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
	Brush.TintColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.0f));
	Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
	Brush.OutlineSettings.Color = FSlateColor(RingColor);
	Brush.OutlineSettings.Width = Thickness;
	return Brush;
}

AActor* FindLoop1ActorByName(UWorld* World, const TCHAR* ActorName)
{
	if (!World || !ActorName)
	{
		return nullptr;
	}

	TArray<AActor*> AllActors;
	UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
	for (AActor* Actor : AllActors)
	{
		if (Actor && (Actor->GetName().Equals(ActorName) || Actor->GetActorNameOrLabel().Equals(ActorName)))
		{
			return Actor;
		}
	}

	return nullptr;
}

const ACampusLoop1ExamTuningActor* FindLoop1ExamTuningActor(const UWorld* World)
{
	return World ? Cast<ACampusLoop1ExamTuningActor>(FindLoop1ActorByName(World->GetWorld(), CampusLoop1ExamTuningActorName)) : nullptr;
}
}

UCampusLoop1ExamWidget::UCampusLoop1ExamWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

TSharedRef<SWidget> UCampusLoop1ExamWidget::RebuildWidget()
{
	CanvasRoot = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CanvasRoot"));
	WidgetTree->RootWidget = CanvasRoot;

	ExamPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ExamPanel"));
	ExamPanel->SetBrushColor(FLinearColor(0.015f, 0.014f, 0.012f, 0.92f));
	if (UCanvasPanelSlot* PanelSlot = CanvasRoot->AddChildToCanvas(ExamPanel))
	{
		PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		PanelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		PanelSlot->SetSize(FVector2D(520.0f, 190.0f));
		PanelSlot->SetPosition(FVector2D::ZeroVector);
	}

	RootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RootBox"));
	ExamPanel->SetContent(RootBox);

	TitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TitleText"));
	TitleText->SetText(NSLOCTEXT("CampusHorror", "Loop1Title", "反应测试"));
	TitleText->SetJustification(ETextJustify::Center);
	TitleText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	TitleText->SetFont(CampusExamFont(30));
	RootBox->AddChildToVerticalBox(TitleText);

	PromptText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PromptText"));
	PromptText->SetJustification(ETextJustify::Center);
	PromptText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	PromptText->SetFont(CampusExamFont(24));
	RootBox->AddChildToVerticalBox(PromptText);

	TimeBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("TimeBar"));
	if (UVerticalBoxSlot* TimeSlot = RootBox->AddChildToVerticalBox(TimeBar))
	{
		TimeSlot->SetPadding(FMargin(24.0f, 16.0f, 24.0f, 8.0f));
	}

	StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StatusText"));
	StatusText->SetJustification(ETextJustify::Center);
	StatusText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	StatusText->SetFont(CampusExamFont(18));
	if (UVerticalBoxSlot* StatusSlot = RootBox->AddChildToVerticalBox(StatusText))
	{
		StatusSlot->SetPadding(FMargin(24.0f, 8.0f, 24.0f, 0.0f));
	}

	ExamButtons.Reset();
	ExamButtonVisuals.Reset();
	ExamButtonRoots.Reset();
	ExamButtonRings.Reset();
	for (int32 ButtonIndex = 0; ButtonIndex < CampusLoop1ButtonCount; ++ButtonIndex)
	{
		ExamButtonRoots.Add(CreateExamButton(ButtonIndex));
	}
	RefreshButtonPlacements();

	UpdateDisplay();
	return Super::RebuildWidget();
}

void UCampusLoop1ExamWidget::StartExam(int32 InStepCount, float InTimeLimitSeconds)
{
	StepCount = FMath::Max(1, InStepCount);
	TimeLimitSeconds = FMath::Max(1.0f, InTimeLimitSeconds);
	RemainingSeconds = TimeLimitSeconds;
	CurrentStep = 0;
	ExpectedButton = INDEX_NONE;
	MistakeCount = 0;
	PromptSequence.Reset();
	for (int32 ButtonIndex = 0; ButtonIndex < ExamButtons.Num(); ++ButtonIndex)
	{
		PromptSequence.Add(ButtonIndex);
	}
	if (PromptSequence.Num() == 0)
	{
		PromptSequence.Add(0);
	}
	for (int32 Index = 0; Index < PromptSequence.Num(); ++Index)
	{
		const int32 SwapIndex = FMath::RandRange(Index, PromptSequence.Num() - 1);
		PromptSequence.Swap(Index, SwapIndex);
	}
	bRunning = true;
	bShowingOutcome = false;
	bSucceeded = false;
	bWaitingForNextPrompt = false;
	bPromptPreviewActive = false;
	PreviewElapsedSeconds = 0.0f;
	PreviewButtonIndex = INDEX_NONE;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(OutcomeTimerHandle);
		World->GetTimerManager().ClearTimer(PromptTimerHandle);
		World->GetTimerManager().ClearTimer(PromptPreviewTimerHandle);
	}
	ShowPromptPreview();
	SetKeyboardFocus();
	UpdateDisplay();
}

void UCampusLoop1ExamWidget::StopExam()
{
	bRunning = false;
	bShowingOutcome = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(OutcomeTimerHandle);
		World->GetTimerManager().ClearTimer(PromptTimerHandle);
		World->GetTimerManager().ClearTimer(PromptPreviewTimerHandle);
	}
	SetActiveButton(INDEX_NONE);
}

void UCampusLoop1ExamWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bRunning)
	{
		return;
	}

	RemainingSeconds -= InDeltaTime;
	if (RemainingSeconds <= 0.0f)
	{
		FailExam();
		return;
	}

	UpdatePromptPreview(InDeltaTime);
	UpdateDisplay();
}

FReply UCampusLoop1ExamWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCampusLoop1ExamWidget::HandleButtonOneClicked()
{
	HandleAnswer(0);
}

void UCampusLoop1ExamWidget::HandleButtonTwoClicked()
{
	HandleAnswer(1);
}

void UCampusLoop1ExamWidget::HandleButtonThreeClicked()
{
	HandleAnswer(2);
}

void UCampusLoop1ExamWidget::HandleButtonFourClicked()
{
	HandleAnswer(3);
}

void UCampusLoop1ExamWidget::HandleButtonFiveClicked()
{
	HandleAnswer(4);
}

void UCampusLoop1ExamWidget::HandleButtonSixClicked()
{
	HandleAnswer(5);
}

void UCampusLoop1ExamWidget::HandleAnswer(int32 ButtonIndex)
{
	if (!bRunning || bWaitingForNextPrompt)
	{
		return;
	}

	if (ButtonIndex != ExpectedButton)
	{
		++MistakeCount;
		UpdateDisplay();
		return;
	}

	++CurrentStep;
	if (CurrentStep >= StepCount)
	{
		CompleteExam();
		return;
	}

	ScheduleNextPrompt();
	UpdateDisplay();
}

void UCampusLoop1ExamWidget::CompleteExam()
{
	bRunning = false;
	bShowingOutcome = true;
	bSucceeded = true;
	bWaitingForNextPrompt = false;
	bPromptPreviewActive = false;
	SetActiveButton(INDEX_NONE);
	UpdateDisplay();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PromptTimerHandle);
		World->GetTimerManager().ClearTimer(PromptPreviewTimerHandle);
		World->GetTimerManager().SetTimer(OutcomeTimerHandle, this, &UCampusLoop1ExamWidget::BroadcastExamCompleted, 1.1f, false);
	}
	else
	{
		BroadcastExamCompleted();
	}
}

void UCampusLoop1ExamWidget::FailExam()
{
	bRunning = false;
	bShowingOutcome = true;
	bSucceeded = false;
	bWaitingForNextPrompt = false;
	bPromptPreviewActive = false;
	SetActiveButton(INDEX_NONE);
	UpdateDisplay();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PromptTimerHandle);
		World->GetTimerManager().ClearTimer(PromptPreviewTimerHandle);
		World->GetTimerManager().SetTimer(OutcomeTimerHandle, this, &UCampusLoop1ExamWidget::BroadcastExamFailed, 1.1f, false);
	}
	else
	{
		BroadcastExamFailed();
	}
}

void UCampusLoop1ExamWidget::BroadcastExamCompleted()
{
	OnExamCompleted.Broadcast();
}

void UCampusLoop1ExamWidget::BroadcastExamFailed()
{
	OnExamFailed.Broadcast();
}

void UCampusLoop1ExamWidget::UpdateDisplay()
{
	if (bShowingOutcome)
	{
		if (PromptText)
		{
			PromptText->SetText(bSucceeded
				? NSLOCTEXT("CampusHorror", "Loop1CompletedPrompt", "铃声响起，灯管忽然爆裂")
				: NSLOCTEXT("CampusHorror", "Loop1FailedPrompt", "收卷铃响，试卷还没有写完"));
		}
		if (StatusText)
		{
			StatusText->SetText(bSucceeded
				? NSLOCTEXT("CampusHorror", "Loop1CompletedStatus", "教室暗了下来")
				: NSLOCTEXT("CampusHorror", "Loop1FailedStatus", "重新回到座位"));
		}
		if (TimeBar)
		{
			TimeBar->SetPercent(0.0f);
		}
		SetActiveButton(INDEX_NONE);
		return;
	}

	if (PromptText)
	{
		PromptText->SetText(bPromptPreviewActive
			? NSLOCTEXT("CampusHorror", "Loop1PromptPreview", "观察收缩圆环，准备点击")
			: (bWaitingForNextPrompt
				? NSLOCTEXT("CampusHorror", "Loop1PromptWaiting", "等待下一个按键")
				: NSLOCTEXT("CampusHorror", "Loop1Prompt", "点击出现的圆形按键")));
	}
	if (StatusText)
	{
		const FText Status = MistakeCount > 0
			? FText::Format(NSLOCTEXT("CampusHorror", "Loop1StatusWithMistake", "进度 {0}/{1}  误点 {2}  剩余 {3}秒"),
				FText::AsNumber(CurrentStep),
				FText::AsNumber(StepCount),
				FText::AsNumber(MistakeCount),
				FText::AsNumber(FMath::CeilToInt(FMath::Max(0.0f, RemainingSeconds))))
			: FText::Format(NSLOCTEXT("CampusHorror", "Loop1Status", "进度 {0}/{1}  剩余 {2}秒"),
				FText::AsNumber(CurrentStep),
				FText::AsNumber(StepCount),
				FText::AsNumber(FMath::CeilToInt(FMath::Max(0.0f, RemainingSeconds))));
		StatusText->SetText(Status);
	}
	if (TimeBar)
	{
		TimeBar->SetPercent(TimeLimitSeconds > 0.0f ? RemainingSeconds / TimeLimitSeconds : 0.0f);
	}
}

void UCampusLoop1ExamWidget::ScheduleNextPrompt()
{
	bWaitingForNextPrompt = true;
	SetActiveButton(INDEX_NONE);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(PromptTimerHandle, this, &UCampusLoop1ExamWidget::ShowPromptPreview, CampusLoop1PromptGapSeconds, false);
	}
	else
	{
		ShowPromptPreview();
	}
}

void UCampusLoop1ExamWidget::ShowPromptPreview()
{
	if (!bRunning || bShowingOutcome)
	{
		return;
	}

	bWaitingForNextPrompt = false;
	PreviewElapsedSeconds = 0.0f;
	if (PromptSequence.Num() == 0)
	{
		PreviewButtonIndex = 0;
	}
	else
	{
		PreviewButtonIndex = PromptSequence[CurrentStep % PromptSequence.Num()];
	}

	bPromptPreviewActive = true;
	ExpectedButton = INDEX_NONE;
	SetActiveButton(PreviewButtonIndex);
	const float PreviewLeadSeconds = GetPreviewLeadSeconds();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PromptPreviewTimerHandle);
		World->GetTimerManager().SetTimer(PromptPreviewTimerHandle, this, &UCampusLoop1ExamWidget::ShowNextPrompt, PreviewLeadSeconds, false);
	}
	UpdateDisplay();
}

void UCampusLoop1ExamWidget::ShowNextPrompt()
{
	if (!bRunning || bShowingOutcome)
	{
		return;
	}

	bPromptPreviewActive = false;
	PreviewElapsedSeconds = GetPreviewLeadSeconds();
	ExpectedButton = PreviewButtonIndex;
	SetActiveButton(ExpectedButton);
	UpdateDisplay();
}

void UCampusLoop1ExamWidget::SetActiveButton(int32 ButtonIndex)
{
	for (int32 Index = 0; Index < ExamButtons.Num(); ++Index)
	{
		if (UButton* Button = ExamButtons[Index])
		{
			const bool bIsPreview = PreviewButtonIndex == Index && bPromptPreviewActive;
			const bool bIsActive = ButtonIndex == Index;
			Button->SetVisibility((bIsActive || bIsPreview) ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
			Button->SetIsEnabled(bIsActive && !bPromptPreviewActive);
		}

		if (UBorder* RingBorder = ExamButtonRings.IsValidIndex(Index) ? ExamButtonRings[Index] : nullptr)
		{
			const bool bShowRing = PreviewButtonIndex == Index && bPromptPreviewActive;
			RingBorder->SetVisibility(bShowRing ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
		}
	}
}

void UCampusLoop1ExamWidget::UpdatePromptPreview(float InDeltaTime)
{
	if (!bPromptPreviewActive || !ExamButtonRings.IsValidIndex(PreviewButtonIndex))
	{
		return;
	}

	const float PreviewLeadSeconds = GetPreviewLeadSeconds();
	PreviewElapsedSeconds = FMath::Min(PreviewLeadSeconds, PreviewElapsedSeconds + InDeltaTime);
	const float Alpha = PreviewLeadSeconds > 0.0f ? PreviewElapsedSeconds / PreviewLeadSeconds : 1.0f;
	const float Scale = FMath::Lerp(GetPreviewStartScale(), 1.0f, Alpha);

	if (UBorder* RingBorder = ExamButtonRings[PreviewButtonIndex])
	{
		RingBorder->SetRenderScale(FVector2D(Scale, Scale));
		const FLinearColor BaseColor = GetExamButtonColor(PreviewButtonIndex);
		RingBorder->SetBrush(MakeRingCircleBrush(
			FLinearColor(BaseColor.R, BaseColor.G, BaseColor.B, FMath::Lerp(0.25f, 0.95f, 1.0f - Alpha * 0.15f)),
			CampusLoop1RingThickness));
	}
}

void UCampusLoop1ExamWidget::RefreshButtonPlacements()
{
	if (!CanvasRoot)
	{
		return;
	}

	APlayerController* PlayerController = GetOwningPlayer();
	UWorld* World = GetWorld();
	if (!World || !PlayerController)
	{
		for (int32 ButtonIndex = 0; ButtonIndex < ExamButtons.Num(); ++ButtonIndex)
		{
			if (UCanvasPanelSlot* ButtonSlot = GetButtonSlot(ButtonIndex))
			{
				ButtonSlot->SetPosition(GetFallbackButtonPosition(ButtonIndex));
			}
		}
		return;
	}

	for (int32 ButtonIndex = 0; ButtonIndex < ExamButtons.Num(); ++ButtonIndex)
	{
		if (UCanvasPanelSlot* ButtonSlot = GetButtonSlot(ButtonIndex))
		{
			const FString ActorLabel = FString::Printf(TEXT("Loop1ExamButtonMarker%d"), ButtonIndex + 1);
			TArray<AActor*> AllActors;
			UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);

			AActor* MarkerActor = nullptr;
			for (AActor* Actor : AllActors)
			{
				if (!Actor)
				{
					continue;
				}

				if (Actor->GetName().Equals(ActorLabel) || Actor->GetActorNameOrLabel().Equals(ActorLabel))
				{
					MarkerActor = Actor;
					break;
				}
			}

			FVector2D ScreenPosition = GetFallbackButtonPosition(ButtonIndex);
			if (MarkerActor)
			{
				FVector2D ProjectedPosition = ScreenPosition;
				if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PlayerController, MarkerActor->GetActorLocation(), ProjectedPosition, false))
				{
					ScreenPosition = ProjectedPosition;
				}
			}

			ButtonSlot->SetPosition(ScreenPosition);
		}
	}
}

UOverlay* UCampusLoop1ExamWidget::CreateExamButton(int32 ButtonIndex)
{
	UOverlay* ButtonRoot = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	const FLinearColor ButtonColor = GetExamButtonColor(ButtonIndex);

	UBorder* RingBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	RingBorder->SetPadding(FMargin(0.0f));
	RingBorder->SetBrush(MakeRingCircleBrush(FLinearColor(ButtonColor.R, ButtonColor.G, ButtonColor.B, 0.9f), CampusLoop1RingThickness));
	RingBorder->SetRenderScale(FVector2D(GetPreviewStartScale(), GetPreviewStartScale()));
	RingBorder->SetVisibility(ESlateVisibility::Hidden);

	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetStyle(FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"));
	UBorder* ButtonVisual = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ButtonVisual->SetPadding(FMargin(0.0f));
	ButtonVisual->SetBrush(MakeFilledCircleBrush(ButtonColor));

	USizeBox* ButtonSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ButtonSize->SetWidthOverride(CampusLoop1ButtonDiameter);
	ButtonSize->SetHeightOverride(CampusLoop1ButtonDiameter);
	ButtonSize->AddChild(ButtonVisual);
	Button->AddChild(ButtonSize);

	USizeBox* RingSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	RingSize->SetWidthOverride(CampusLoop1ButtonDiameter);
	RingSize->SetHeightOverride(CampusLoop1ButtonDiameter);
	RingSize->AddChild(RingBorder);

	if (UOverlaySlot* RingSlot = ButtonRoot->AddChildToOverlay(RingSize))
	{
		RingSlot->SetHorizontalAlignment(HAlign_Center);
		RingSlot->SetVerticalAlignment(VAlign_Center);
	}

	if (UOverlaySlot* ButtonOverlaySlot = ButtonRoot->AddChildToOverlay(Button))
	{
		ButtonOverlaySlot->SetHorizontalAlignment(HAlign_Center);
		ButtonOverlaySlot->SetVerticalAlignment(VAlign_Center);
	}

	if (UCanvasPanelSlot* ButtonSlot = CanvasRoot->AddChildToCanvas(ButtonRoot))
	{
		ButtonSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		ButtonSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		ButtonSlot->SetPosition(GetFallbackButtonPosition(ButtonIndex));
		ButtonSlot->SetSize(FVector2D(CampusLoop1ButtonDiameter, CampusLoop1ButtonDiameter));
	}

	switch (ButtonIndex)
	{
	case 0:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonOneClicked);
		break;
	case 1:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonTwoClicked);
		break;
	case 2:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonThreeClicked);
		break;
	case 3:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonFourClicked);
		break;
	case 4:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonFiveClicked);
		break;
	case 5:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonSixClicked);
		break;
	default:
		break;
	}

	Button->SetVisibility(ESlateVisibility::Hidden);
	Button->SetIsEnabled(false);
	ExamButtons.Add(Button);
	ExamButtonVisuals.Add(ButtonVisual);
	ExamButtonRings.Add(RingBorder);
	return ButtonRoot;
}

UCanvasPanelSlot* UCampusLoop1ExamWidget::GetButtonSlot(int32 ButtonIndex) const
{
	return ExamButtonRoots.IsValidIndex(ButtonIndex) ? Cast<UCanvasPanelSlot>(ExamButtonRoots[ButtonIndex]->Slot) : nullptr;
}

float UCampusLoop1ExamWidget::GetPreviewLeadSeconds() const
{
	if (const ACampusLoop1ExamTuningActor* TuningActor = FindLoop1ExamTuningActor(GetWorld()))
	{
		return FMath::Max(0.1f, TuningActor->PreviewLeadSeconds);
	}

	return 1.0f;
}

float UCampusLoop1ExamWidget::GetPreviewStartScale() const
{
	if (const ACampusLoop1ExamTuningActor* TuningActor = FindLoop1ExamTuningActor(GetWorld()))
	{
		return FMath::Max(1.0f, TuningActor->PreviewStartScale);
	}

	return 2.0f;
}

FVector2D UCampusLoop1ExamWidget::GetFallbackButtonPosition(int32 ButtonIndex) const
{
	FVector2D NormalizedPosition = FVector2D(0.5f, 0.5f);
	if (const ACampusLoop1ExamTuningActor* TuningActor = FindLoop1ExamTuningActor(GetWorld()))
	{
		switch (ButtonIndex)
		{
		case 0:
			NormalizedPosition = TuningActor->ButtonPosition1;
			break;
		case 1:
			NormalizedPosition = TuningActor->ButtonPosition2;
			break;
		case 2:
			NormalizedPosition = TuningActor->ButtonPosition3;
			break;
		case 3:
			NormalizedPosition = TuningActor->ButtonPosition4;
			break;
		case 4:
			NormalizedPosition = TuningActor->ButtonPosition5;
			break;
		case 5:
			NormalizedPosition = TuningActor->ButtonPosition6;
			break;
		default:
			break;
		}
	}
	else
	{
		static const FVector2D DefaultPositions[CampusLoop1ButtonCount] =
		{
			FVector2D(0.05f, 0.07f),
			FVector2D(0.32f, 0.07f),
			FVector2D(0.59f, 0.07f),
			FVector2D(0.05f, 0.57f),
			FVector2D(0.32f, 0.57f),
			FVector2D(0.59f, 0.57f)
		};

		NormalizedPosition = DefaultPositions[FMath::Clamp(ButtonIndex, 0, CampusLoop1ButtonCount - 1)];
	}

	NormalizedPosition.X = FMath::Clamp(NormalizedPosition.X, 0.0f, 1.0f);
	NormalizedPosition.Y = FMath::Clamp(NormalizedPosition.Y, 0.0f, 1.0f);

	FVector2D ViewportSize(1920.0f, 1080.0f);
	float ViewportScale = 1.0f;
	if (GetWorld())
	{
		if (const UGameViewportClient* GameViewport = GetWorld()->GetGameViewport())
		{
			FVector2D ActualViewportSize;
			GameViewport->GetViewportSize(ActualViewportSize);
			if (ActualViewportSize.X > 0.0f && ActualViewportSize.Y > 0.0f)
			{
				ViewportSize = ActualViewportSize;
			}
		}
	}

	if (const UWorld* World = GetWorld())
	{
		ViewportScale = UWidgetLayoutLibrary::GetViewportScale(World);
	}

	const FVector2D SlateViewportSize = ViewportScale > 0.0f ? (ViewportSize / ViewportScale) : ViewportSize;
	return FVector2D(NormalizedPosition.X * SlateViewportSize.X, NormalizedPosition.Y * SlateViewportSize.Y);
}
