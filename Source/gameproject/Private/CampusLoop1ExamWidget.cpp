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
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"

namespace
{
constexpr int32 CampusLoop1ButtonCount = 10;
constexpr float CampusLoop1ButtonDiameter = 96.0f;
constexpr float CampusLoop1RingThickness = 6.0f;
constexpr float CampusLoop1DragPathThickness = 8.0f;
constexpr float CampusLoop1DragTargetDiameter = 58.0f;
constexpr float CampusLoop1DragTargetDotDiameter = 18.0f;
constexpr float CampusLoop1DragTargetTolerance = 12.0f;
constexpr float CampusLoop1CriticalSeconds = 5.0f;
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

FSlateBrush MakeRoundedBoxBrush(const FLinearColor& FillColor)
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

ECampusLoop1ExamPromptType ToExamPromptType(ECampusLoop1ConfiguredInteractionType ConfiguredType)
{
	switch (ConfiguredType)
	{
	case ECampusLoop1ConfiguredInteractionType::Hold:
		return ECampusLoop1ExamPromptType::Hold;
	case ECampusLoop1ConfiguredInteractionType::Drag:
		return ECampusLoop1ExamPromptType::Drag;
	case ECampusLoop1ConfiguredInteractionType::Click:
	default:
		return ECampusLoop1ExamPromptType::Click;
	}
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
	TitleText->SetText(NSLOCTEXT("CampusHorror", "Loop1Title", "数学考试"));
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

	StartExamButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("StartExamButton"));
	StartExamButton->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleStartExamClicked);
	StartExamButton->SetCursor(EMouseCursor::Hand);
	if (UVerticalBoxSlot* ButtonSlot = RootBox->AddChildToVerticalBox(StartExamButton))
	{
		ButtonSlot->SetPadding(FMargin(160.0f, 14.0f, 160.0f, 0.0f));
		ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
	}

	StartExamButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StartExamButtonText"));
	StartExamButtonText->SetJustification(ETextJustify::Center);
	StartExamButtonText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	StartExamButtonText->SetFont(CampusExamFont(20));
	StartExamButtonText->SetText(FText::FromString(TEXT("开始考试")));
	StartExamButton->AddChild(StartExamButtonText);

	ExamButtons.Reset();
	ExamButtonVisuals.Reset();
	ExamButtonHoldFills.Reset();
	ExamButtonRoots.Reset();
	ExamButtonRings.Reset();
	CreateDragCues();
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
	bExamArmed = false;
	PromptSequence.Reset();
	for (int32 ButtonIndex = 0; ButtonIndex < ExamButtons.Num(); ++ButtonIndex)
	{
		PromptSequence.Add(ButtonIndex);
	}
	if (PromptSequence.Num() == 0)
	{
		PromptSequence.Add(0);
	}
	PromptTypes.Reset();
	for (int32 StepIndex = 0; StepIndex < StepCount; ++StepIndex)
	{
		const int32 ButtonIndex = PromptSequence.IsValidIndex(StepIndex) ? PromptSequence[StepIndex] : (StepIndex % CampusLoop1ButtonCount);
		PromptTypes.Add(GetConfiguredPromptType(ButtonIndex));
	}

	ActivePromptType = ECampusLoop1ExamPromptType::Click;
	bRunning = true;
	bShowingOutcome = false;
	bSucceeded = false;
	bWaitingForNextPrompt = false;
	bPromptPreviewActive = false;
	PreviewElapsedSeconds = 0.0f;
	PreviewButtonIndex = INDEX_NONE;
	ResetInteractionState();
	SetActiveButton(INDEX_NONE);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(OutcomeTimerHandle);
		World->GetTimerManager().ClearTimer(PromptTimerHandle);
		World->GetTimerManager().ClearTimer(PromptPreviewTimerHandle);
	}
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
	ResetInteractionState();
}

void UCampusLoop1ExamWidget::SetRetryMode(bool bInRetryMode)
{
	bRetryMode = bInRetryMode;
	UpdateDisplay();
}

void UCampusLoop1ExamWidget::SetExamBellSounds(USoundBase* InStartBellSound, USoundBase* InEndBellSound)
{
	StartBellSound = InStartBellSound;
	EndBellSound = InEndBellSound;
}

void UCampusLoop1ExamWidget::SetWritingSound(USoundBase* InWritingSound)
{
	WritingSound = InWritingSound;
}

void UCampusLoop1ExamWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bRunning)
	{
		return;
	}

	if (!bExamArmed)
	{
		UpdateDisplay();
		return;
	}

	RemainingSeconds -= InDeltaTime;
	if (RemainingSeconds <= 0.0f)
	{
		FailExam();
		return;
	}

	UpdatePromptPreview(InDeltaTime);
	UpdateHoldInteraction(InDeltaTime);
	UpdateDragInteraction();
	UpdateDragCuePlacement();
	UpdateDisplay();
}

FReply UCampusLoop1ExamWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCampusLoop1ExamWidget::HandleStartExamClicked()
{
	if (bShowingOutcome && bSucceeded)
	{
		BroadcastExamCompleted();
		return;
	}

	if (!bRunning || bExamArmed || bShowingOutcome)
	{
		return;
	}

	BeginPromptSequence();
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

void UCampusLoop1ExamWidget::HandleButtonSevenClicked()
{
	HandleAnswer(6);
}

void UCampusLoop1ExamWidget::HandleButtonEightClicked()
{
	HandleAnswer(7);
}

void UCampusLoop1ExamWidget::HandleButtonNineClicked()
{
	HandleAnswer(8);
}

void UCampusLoop1ExamWidget::HandleButtonTenClicked()
{
	HandleAnswer(9);
}

void UCampusLoop1ExamWidget::HandleButtonOnePressed()
{
	HandleButtonPressed(0);
}

void UCampusLoop1ExamWidget::HandleButtonTwoPressed()
{
	HandleButtonPressed(1);
}

void UCampusLoop1ExamWidget::HandleButtonThreePressed()
{
	HandleButtonPressed(2);
}

void UCampusLoop1ExamWidget::HandleButtonFourPressed()
{
	HandleButtonPressed(3);
}

void UCampusLoop1ExamWidget::HandleButtonFivePressed()
{
	HandleButtonPressed(4);
}

void UCampusLoop1ExamWidget::HandleButtonSixPressed()
{
	HandleButtonPressed(5);
}

void UCampusLoop1ExamWidget::HandleButtonSevenPressed()
{
	HandleButtonPressed(6);
}

void UCampusLoop1ExamWidget::HandleButtonEightPressed()
{
	HandleButtonPressed(7);
}

void UCampusLoop1ExamWidget::HandleButtonNinePressed()
{
	HandleButtonPressed(8);
}

void UCampusLoop1ExamWidget::HandleButtonTenPressed()
{
	HandleButtonPressed(9);
}

void UCampusLoop1ExamWidget::HandleButtonReleased()
{
	if (bHoldActive)
	{
		if (HoldElapsedSeconds >= GetHoldRequiredSeconds(PressedButtonIndex))
		{
			CompleteCurrentPrompt();
		}
		else
		{
			RegisterMistake();
			ResetInteractionState();
		}
		return;
	}

	if (bDragActive)
	{
		if (HasReachedDragTarget())
		{
			CompleteCurrentPrompt();
		}
		else
		{
			RegisterMistake();
			ResetInteractionState();
		}
	}
}

void UCampusLoop1ExamWidget::HandleAnswer(int32 ButtonIndex)
{
	if (ActivePromptType != ECampusLoop1ExamPromptType::Click)
	{
		return;
	}

	if (!CanInteractWithButton(ButtonIndex))
	{
		RegisterMistake();
		return;
	}

	CompleteCurrentPrompt();
}

void UCampusLoop1ExamWidget::HandleButtonPressed(int32 ButtonIndex)
{
	if (ActivePromptType == ECampusLoop1ExamPromptType::Click)
	{
		return;
	}

	if (!CanInteractWithButton(ButtonIndex))
	{
		RegisterMistake();
		return;
	}

	PressedButtonIndex = ButtonIndex;
	HoldElapsedSeconds = 0.0f;
	DragDistance = 0.0f;
	DragStartPosition = GetMousePositionInViewport();
	ActiveDragTargetOffset = GetDragTargetOffset(ButtonIndex);
	LastMousePosition = DragStartPosition;

	if (ActivePromptType == ECampusLoop1ExamPromptType::Hold)
	{
		bHoldActive = true;
		bDragActive = false;
	}
	else if (ActivePromptType == ECampusLoop1ExamPromptType::Drag)
	{
		bDragActive = true;
		bHoldActive = false;
	}
}

void UCampusLoop1ExamWidget::CompleteCurrentPrompt()
{
	if (!bRunning || bWaitingForNextPrompt)
	{
		return;
	}

	if (WritingSound)
	{
		UGameplayStatics::PlaySound2D(this, WritingSound);
	}

	ResetInteractionState();
	++CurrentStep;
	if (CurrentStep >= StepCount)
	{
		CompleteExam();
		return;
	}

	ScheduleNextPrompt();
	UpdateDisplay();
}

void UCampusLoop1ExamWidget::RegisterMistake()
{
	if (!bRunning || bWaitingForNextPrompt || bPromptPreviewActive || bShowingOutcome)
	{
		return;
	}

	++MistakeCount;
	UpdateDisplay();
}

void UCampusLoop1ExamWidget::CompleteExam()
{
	if (EndBellSound)
	{
		UGameplayStatics::PlaySound2D(this, EndBellSound);
	}

	bRunning = false;
	bShowingOutcome = true;
	bSucceeded = true;
	bWaitingForNextPrompt = false;
	bPromptPreviewActive = false;
	ResetInteractionState();
	SetActiveButton(INDEX_NONE);
	UpdateDisplay();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PromptTimerHandle);
		World->GetTimerManager().ClearTimer(PromptPreviewTimerHandle);
		World->GetTimerManager().ClearTimer(OutcomeTimerHandle);
	}
}

void UCampusLoop1ExamWidget::FailExam()
{
	if (EndBellSound)
	{
		UGameplayStatics::PlaySound2D(this, EndBellSound);
	}

	bRunning = false;
	bShowingOutcome = true;
	bSucceeded = false;
	bWaitingForNextPrompt = false;
	bPromptPreviewActive = false;
	ResetInteractionState();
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

void UCampusLoop1ExamWidget::BeginPromptSequence()
{
	bExamArmed = true;
	RemainingSeconds = TimeLimitSeconds;
	ShowPromptPreview();
	SetKeyboardFocus();
	UpdateDisplay();
}

void UCampusLoop1ExamWidget::UpdateDisplay()
{
	if (bShowingOutcome)
	{
		if (PromptText)
		{
			PromptText->SetText(bSucceeded
				? FText::FromString(TEXT("\u8003\u8bd5\u7ed3\u675f"))
				: FText::FromString(TEXT("\u65f6\u95f4\u5230\u4e86")));
		}
		if (StatusText)
		{
			StatusText->SetText(FText::GetEmpty());
			StatusText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		}
		if (TimeBar)
		{
			TimeBar->SetPercent(0.0f);
		}
		if (StartExamButton)
		{
			StartExamButton->SetVisibility(bSucceeded ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
			StartExamButton->SetIsEnabled(bSucceeded);
			if (StartExamButtonText)
			{
				StartExamButtonText->SetText(FText::FromString(TEXT("\u7ed3\u675f\u8003\u8bd5")));
			}
		}
		SetActiveButton(INDEX_NONE);
		return;
	}

	if (PromptText)
	{
		if (!bExamArmed)
		{
			PromptText->SetText(FText::FromString(TEXT("\u70b9\u51fb\u5f00\u59cb\u540e\u8fdb\u5165\u7b54\u9898")));
		}
		else
		{
			FText ActivePrompt = FText::FromString(TEXT("\u70b9\u51fb\u5706\u5f62\u6309\u952e"));
			if (ActivePromptType == ECampusLoop1ExamPromptType::Hold)
			{
				ActivePrompt = FText::FromString(TEXT("\u957f\u6309\u5706\u5f62\u6309\u952e"));
			}
			else if (ActivePromptType == ECampusLoop1ExamPromptType::Drag)
			{
				ActivePrompt = FText::FromString(TEXT("\u62d6\u52a8\u5706\u5f62\u6309\u952e"));
			}

			PromptText->SetText(ActivePrompt);
		}
	}

	if (StatusText)
	{
		if (!bExamArmed)
		{
			StatusText->SetText(FText::FromString(TEXT("\u9650\u65f6 20 \u79d2")));
			StatusText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		}
		else
		{
			const int32 RemainingWholeSeconds = FMath::CeilToInt(FMath::Max(0.0f, RemainingSeconds));
			const FText Status = FText::Format(
				FText::FromString(TEXT("\u8fdb\u5ea6 {0}/{1}  \u5269\u4f59 {2} \u79d2")),
				FText::AsNumber(CurrentStep),
				FText::AsNumber(StepCount),
				FText::AsNumber(RemainingWholeSeconds));
			StatusText->SetText(Status);

			if (RemainingSeconds <= CampusLoop1CriticalSeconds)
			{
				const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld() ? GetWorld()->GetTimeSeconds() * 11.0f : 0.0f);
				StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(
					1.0f,
					0.25f + 0.55f * Pulse,
					0.25f + 0.35f * Pulse,
					1.0f)));
			}
			else
			{
				StatusText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
			}
		}
	}

	if (TimeBar)
	{
		TimeBar->SetPercent(bExamArmed && TimeLimitSeconds > 0.0f ? RemainingSeconds / TimeLimitSeconds : 1.0f);
	}

	if (StartExamButton)
	{
		StartExamButton->SetVisibility((bRunning && !bShowingOutcome && !bExamArmed) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		StartExamButton->SetIsEnabled(!bExamArmed);
		if (StartExamButtonText)
		{
			StartExamButtonText->SetText(FText::FromString(bRetryMode ? TEXT("\u91cd\u65b0\u8003\u8bd5") : TEXT("\u5f00\u59cb\u8003\u8bd5")));
		}
	}
}

void UCampusLoop1ExamWidget::ScheduleNextPrompt()
{
	bWaitingForNextPrompt = true;
	ResetInteractionState();
	SetActiveButton(INDEX_NONE);
	ShowPromptPreview();
}

void UCampusLoop1ExamWidget::ShowPromptPreview()
{
	if (!bRunning || bShowingOutcome)
	{
		return;
	}

	bWaitingForNextPrompt = false;
	PreviewElapsedSeconds = 0.0f;
	ActivePromptType = PromptTypes.IsValidIndex(CurrentStep) ? PromptTypes[CurrentStep] : ECampusLoop1ExamPromptType::Click;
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
	ResetInteractionState();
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

		const bool bIsPreview = PreviewButtonIndex == Index && bPromptPreviewActive;
		const bool bIsActive = ButtonIndex == Index;
		const bool bShowHoldStyle = ActivePromptType == ECampusLoop1ExamPromptType::Hold && (bIsActive || bIsPreview);
		const float RequiredHoldSeconds = GetHoldRequiredSeconds(Index);
		const float HoldProgress = bHoldActive && PressedButtonIndex == Index && RequiredHoldSeconds > 0.0f
			? FMath::Clamp(HoldElapsedSeconds / RequiredHoldSeconds, 0.0f, 1.0f)
			: 0.0f;
		UpdateHoldButtonVisual(Index, HoldProgress, bShowHoldStyle);
	}
	UpdateDragCueVisibility();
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

void UCampusLoop1ExamWidget::UpdateHoldInteraction(float InDeltaTime)
{
	if (!bHoldActive || !CanInteractWithButton(PressedButtonIndex))
	{
		return;
	}

	const float RequiredHoldSeconds = GetHoldRequiredSeconds(PressedButtonIndex);
	HoldElapsedSeconds = FMath::Min(RequiredHoldSeconds, HoldElapsedSeconds + InDeltaTime);
	const float Progress = RequiredHoldSeconds > 0.0f ? HoldElapsedSeconds / RequiredHoldSeconds : 1.0f;
	UpdateHoldButtonVisual(PressedButtonIndex, Progress, true);

	if (HoldElapsedSeconds >= RequiredHoldSeconds)
	{
		CompleteCurrentPrompt();
	}
}

void UCampusLoop1ExamWidget::UpdateDragInteraction()
{
	if (!bDragActive || !CanInteractWithButton(PressedButtonIndex))
	{
		return;
	}

	LastMousePosition = GetMousePositionInViewport();
	const FVector2D MouseOffset = LastMousePosition - DragStartPosition;
	const FVector2D TargetOffset = ActiveDragTargetOffset.IsNearlyZero() ? GetDragTargetOffset(PressedButtonIndex) : ActiveDragTargetOffset;
	const float TargetDistance = FMath::Max(1.0f, TargetOffset.Size());
	const FVector2D TargetDirection = TargetOffset / TargetDistance;
	DragDistance = FMath::Max(0.0f, FVector2D::DotProduct(MouseOffset, TargetDirection));

	if (ExamButtonRoots.IsValidIndex(PressedButtonIndex))
	{
		if (UOverlay* ButtonRoot = ExamButtonRoots[PressedButtonIndex])
		{
			const FVector2D VisualOffset = TargetDirection * FMath::Clamp(DragDistance, 0.0f, TargetDistance);
			ButtonRoot->SetRenderTranslation(VisualOffset);
		}
	}

	if (HasReachedDragTarget())
	{
		CompleteCurrentPrompt();
	}
}

void UCampusLoop1ExamWidget::ResetInteractionState()
{
	bHoldActive = false;
	bDragActive = false;
	PressedButtonIndex = INDEX_NONE;
	HoldElapsedSeconds = 0.0f;
	DragDistance = 0.0f;
	DragStartPosition = FVector2D::ZeroVector;
	ActiveDragTargetOffset = FVector2D::ZeroVector;
	LastMousePosition = FVector2D::ZeroVector;
	ResetButtonVisuals();
}

void UCampusLoop1ExamWidget::ResetButtonVisuals()
{
	for (int32 Index = 0; Index < ExamButtonRoots.Num(); ++Index)
	{
		if (UOverlay* ButtonRoot = ExamButtonRoots[Index])
		{
			ButtonRoot->SetRenderScale(FVector2D(1.0f, 1.0f));
			ButtonRoot->SetRenderTranslation(FVector2D::ZeroVector);
		}

		if (UBorder* ButtonVisual = ExamButtonVisuals.IsValidIndex(Index) ? ExamButtonVisuals[Index] : nullptr)
		{
			ButtonVisual->SetBrush(MakeFilledCircleBrush(GetExamButtonColor(Index)));
		}

		if (UBorder* HoldFill = ExamButtonHoldFills.IsValidIndex(Index) ? ExamButtonHoldFills[Index] : nullptr)
		{
			HoldFill->SetVisibility(ESlateVisibility::Hidden);
			HoldFill->SetRenderScale(FVector2D::ZeroVector);
		}
	}
}

void UCampusLoop1ExamWidget::UpdateHoldButtonVisual(int32 ButtonIndex, float Progress, bool bShowHoldStyle)
{
	const FLinearColor ButtonColor = GetExamButtonColor(ButtonIndex);
	if (UBorder* ButtonVisual = ExamButtonVisuals.IsValidIndex(ButtonIndex) ? ExamButtonVisuals[ButtonIndex] : nullptr)
	{
		ButtonVisual->SetBrush(bShowHoldStyle
			? MakeRingCircleBrush(FLinearColor(ButtonColor.R, ButtonColor.G, ButtonColor.B, 0.98f), CampusLoop1RingThickness)
			: MakeFilledCircleBrush(ButtonColor));
	}

	if (UBorder* HoldFill = ExamButtonHoldFills.IsValidIndex(ButtonIndex) ? ExamButtonHoldFills[ButtonIndex] : nullptr)
	{
		const float FillScale = FMath::Clamp(Progress, 0.0f, 1.0f);
		HoldFill->SetBrush(MakeFilledCircleBrush(FLinearColor(ButtonColor.R, ButtonColor.G, ButtonColor.B, 0.86f)));
		HoldFill->SetVisibility(bShowHoldStyle ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		HoldFill->SetRenderScale(FVector2D(FillScale, FillScale));
	}
}

void UCampusLoop1ExamWidget::CreateDragCues()
{
	if (!CanvasRoot)
	{
		return;
	}

	DragPathLine = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("DragPathLine"));
	DragPathLine->SetPadding(FMargin(0.0f));
	DragPathLine->SetBrush(MakeRoundedBoxBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.42f)));
	DragPathLine->SetRenderTransformPivot(FVector2D(0.0f, 0.5f));
	DragPathLine->SetVisibility(ESlateVisibility::Hidden);
	if (UCanvasPanelSlot* PathSlot = CanvasRoot->AddChildToCanvas(DragPathLine))
	{
		PathSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		PathSlot->SetAlignment(FVector2D(0.0f, 0.5f));
		PathSlot->SetPosition(FVector2D::ZeroVector);
		PathSlot->SetSize(FVector2D(120.0f, CampusLoop1DragPathThickness));
		PathSlot->SetZOrder(5);
	}

	DragTargetRoot = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("DragTargetRoot"));
	DragTargetRoot->SetVisibility(ESlateVisibility::Hidden);

	DragTargetRing = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("DragTargetRing"));
	DragTargetRing->SetPadding(FMargin(0.0f));
	DragTargetRing->SetBrush(MakeRingCircleBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.92f), CampusLoop1RingThickness));

	USizeBox* TargetRingSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("DragTargetRingSize"));
	TargetRingSize->SetWidthOverride(CampusLoop1DragTargetDiameter);
	TargetRingSize->SetHeightOverride(CampusLoop1DragTargetDiameter);
	TargetRingSize->AddChild(DragTargetRing);
	if (UOverlaySlot* RingSlot = DragTargetRoot->AddChildToOverlay(TargetRingSize))
	{
		RingSlot->SetHorizontalAlignment(HAlign_Center);
		RingSlot->SetVerticalAlignment(VAlign_Center);
	}

	DragTargetDot = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("DragTargetDot"));
	DragTargetDot->SetPadding(FMargin(0.0f));
	DragTargetDot->SetBrush(MakeFilledCircleBrush(FLinearColor(1.0f, 1.0f, 1.0f, 0.92f)));

	USizeBox* TargetDotSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("DragTargetDotSize"));
	TargetDotSize->SetWidthOverride(CampusLoop1DragTargetDotDiameter);
	TargetDotSize->SetHeightOverride(CampusLoop1DragTargetDotDiameter);
	TargetDotSize->AddChild(DragTargetDot);
	if (UOverlaySlot* DotSlot = DragTargetRoot->AddChildToOverlay(TargetDotSize))
	{
		DotSlot->SetHorizontalAlignment(HAlign_Center);
		DotSlot->SetVerticalAlignment(VAlign_Center);
	}

	if (UCanvasPanelSlot* TargetSlot = CanvasRoot->AddChildToCanvas(DragTargetRoot))
	{
		TargetSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		TargetSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		TargetSlot->SetPosition(FVector2D::ZeroVector);
		TargetSlot->SetSize(FVector2D(CampusLoop1DragTargetDiameter, CampusLoop1DragTargetDiameter));
		TargetSlot->SetZOrder(6);
	}
}

void UCampusLoop1ExamWidget::UpdateDragCueVisibility()
{
	const bool bShowDragCue = bRunning
		&& !bShowingOutcome
		&& !bWaitingForNextPrompt
		&& ActivePromptType == ECampusLoop1ExamPromptType::Drag
		&& ((bPromptPreviewActive && PreviewButtonIndex != INDEX_NONE) || (!bPromptPreviewActive && ExpectedButton != INDEX_NONE));

	const ESlateVisibility CueVisibility = bShowDragCue ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
	if (DragPathLine)
	{
		DragPathLine->SetVisibility(CueVisibility);
	}
	if (DragTargetRoot)
	{
		DragTargetRoot->SetVisibility(CueVisibility);
	}

	if (bShowDragCue)
	{
		UpdateDragCuePlacement();
	}
}

void UCampusLoop1ExamWidget::UpdateDragCuePlacement()
{
	const int32 CueButtonIndex = bPromptPreviewActive ? PreviewButtonIndex : ExpectedButton;
	if (CueButtonIndex == INDEX_NONE)
	{
		return;
	}

	const FVector2D StartPosition = GetButtonCenterPosition(CueButtonIndex);
	const FVector2D TargetOffset = GetDragTargetOffset(CueButtonIndex);
	const FVector2D EndPosition = StartPosition + TargetOffset;
	const float PathLength = TargetOffset.Size();
	const float PathAngle = FMath::RadiansToDegrees(FMath::Atan2(TargetOffset.Y, TargetOffset.X));
	const FLinearColor ButtonColor = GetExamButtonColor(CueButtonIndex);

	if (DragPathLine)
	{
		DragPathLine->SetBrush(MakeRoundedBoxBrush(FLinearColor(ButtonColor.R, ButtonColor.G, ButtonColor.B, 0.46f)));
		DragPathLine->SetRenderTransformAngle(PathAngle);
		if (UCanvasPanelSlot* PathSlot = Cast<UCanvasPanelSlot>(DragPathLine->Slot))
		{
			PathSlot->SetPosition(StartPosition);
			PathSlot->SetSize(FVector2D(PathLength, CampusLoop1DragPathThickness));
		}
	}

	if (DragTargetRing)
	{
		DragTargetRing->SetBrush(MakeRingCircleBrush(FLinearColor(ButtonColor.R, ButtonColor.G, ButtonColor.B, 0.95f), CampusLoop1RingThickness));
	}
	if (DragTargetDot)
	{
		DragTargetDot->SetBrush(MakeFilledCircleBrush(FLinearColor(ButtonColor.R, ButtonColor.G, ButtonColor.B, 0.95f)));
	}
	if (DragTargetRoot)
	{
		if (UCanvasPanelSlot* TargetSlot = Cast<UCanvasPanelSlot>(DragTargetRoot->Slot))
		{
			TargetSlot->SetPosition(EndPosition);
		}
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
		UpdateDragCuePlacement();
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
	UpdateDragCuePlacement();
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

	UOverlay* ButtonFace = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());

	UBorder* HoldFill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	HoldFill->SetPadding(FMargin(0.0f));
	HoldFill->SetBrush(MakeFilledCircleBrush(FLinearColor(ButtonColor.R, ButtonColor.G, ButtonColor.B, 0.86f)));
	HoldFill->SetRenderScale(FVector2D::ZeroVector);
	HoldFill->SetVisibility(ESlateVisibility::Hidden);

	USizeBox* HoldFillSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	HoldFillSize->SetWidthOverride(CampusLoop1ButtonDiameter);
	HoldFillSize->SetHeightOverride(CampusLoop1ButtonDiameter);
	HoldFillSize->AddChild(HoldFill);
	if (UOverlaySlot* HoldFillSlot = ButtonFace->AddChildToOverlay(HoldFillSize))
	{
		HoldFillSlot->SetHorizontalAlignment(HAlign_Center);
		HoldFillSlot->SetVerticalAlignment(VAlign_Center);
	}

	UBorder* ButtonVisual = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ButtonVisual->SetPadding(FMargin(0.0f));
	ButtonVisual->SetBrush(MakeFilledCircleBrush(ButtonColor));

	USizeBox* ButtonVisualSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ButtonVisualSize->SetWidthOverride(CampusLoop1ButtonDiameter);
	ButtonVisualSize->SetHeightOverride(CampusLoop1ButtonDiameter);
	ButtonVisualSize->AddChild(ButtonVisual);
	if (UOverlaySlot* ButtonVisualSlot = ButtonFace->AddChildToOverlay(ButtonVisualSize))
	{
		ButtonVisualSlot->SetHorizontalAlignment(HAlign_Center);
		ButtonVisualSlot->SetVerticalAlignment(VAlign_Center);
	}

	USizeBox* ButtonSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ButtonSize->SetWidthOverride(CampusLoop1ButtonDiameter);
	ButtonSize->SetHeightOverride(CampusLoop1ButtonDiameter);
	ButtonSize->AddChild(ButtonFace);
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
		ButtonSlot->SetZOrder(10);
	}

	switch (ButtonIndex)
	{
	case 0:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonOneClicked);
		Button->OnPressed.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonOnePressed);
		break;
	case 1:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonTwoClicked);
		Button->OnPressed.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonTwoPressed);
		break;
	case 2:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonThreeClicked);
		Button->OnPressed.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonThreePressed);
		break;
	case 3:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonFourClicked);
		Button->OnPressed.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonFourPressed);
		break;
	case 4:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonFiveClicked);
		Button->OnPressed.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonFivePressed);
		break;
	case 5:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonSixClicked);
		Button->OnPressed.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonSixPressed);
		break;
	case 6:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonSevenClicked);
		Button->OnPressed.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonSevenPressed);
		break;
	case 7:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonEightClicked);
		Button->OnPressed.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonEightPressed);
		break;
	case 8:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonNineClicked);
		Button->OnPressed.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonNinePressed);
		break;
	case 9:
		Button->OnClicked.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonTenClicked);
		Button->OnPressed.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonTenPressed);
		break;
	default:
		break;
	}
	Button->OnReleased.AddDynamic(this, &UCampusLoop1ExamWidget::HandleButtonReleased);

	Button->SetVisibility(ESlateVisibility::Hidden);
	Button->SetIsEnabled(false);
	ExamButtons.Add(Button);
	ExamButtonVisuals.Add(ButtonVisual);
	ExamButtonHoldFills.Add(HoldFill);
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

float UCampusLoop1ExamWidget::GetHoldRequiredSeconds(int32 ButtonIndex) const
{
	if (const ACampusLoop1ExamTuningActor* TuningActor = FindLoop1ExamTuningActor(GetWorld()))
	{
		switch (ButtonIndex)
		{
		case 0:
			return FMath::Max(0.1f, TuningActor->HoldRequiredSeconds1);
		case 1:
			return FMath::Max(0.1f, TuningActor->HoldRequiredSeconds2);
		case 2:
			return FMath::Max(0.1f, TuningActor->HoldRequiredSeconds3);
		case 3:
			return FMath::Max(0.1f, TuningActor->HoldRequiredSeconds4);
		case 4:
			return FMath::Max(0.1f, TuningActor->HoldRequiredSeconds5);
		case 5:
			return FMath::Max(0.1f, TuningActor->HoldRequiredSeconds6);
		case 6:
			return FMath::Max(0.1f, TuningActor->HoldRequiredSeconds7);
		case 7:
			return FMath::Max(0.1f, TuningActor->HoldRequiredSeconds8);
		case 8:
			return FMath::Max(0.1f, TuningActor->HoldRequiredSeconds9);
		case 9:
			return FMath::Max(0.1f, TuningActor->HoldRequiredSeconds10);
		default:
			break;
		}
		return FMath::Max(0.1f, TuningActor->HoldRequiredSeconds);
	}

	return 0.75f;
}

ECampusLoop1ExamPromptType UCampusLoop1ExamWidget::GetConfiguredPromptType(int32 ButtonIndex) const
{
	if (const ACampusLoop1ExamTuningActor* TuningActor = FindLoop1ExamTuningActor(GetWorld()))
	{
		switch (ButtonIndex)
		{
		case 0:
			return ToExamPromptType(TuningActor->ButtonInteractionType1);
		case 1:
			return ToExamPromptType(TuningActor->ButtonInteractionType2);
		case 2:
			return ToExamPromptType(TuningActor->ButtonInteractionType3);
		case 3:
			return ToExamPromptType(TuningActor->ButtonInteractionType4);
		case 4:
			return ToExamPromptType(TuningActor->ButtonInteractionType5);
		case 5:
			return ToExamPromptType(TuningActor->ButtonInteractionType6);
		case 6:
			return ToExamPromptType(TuningActor->ButtonInteractionType7);
		case 7:
			return ToExamPromptType(TuningActor->ButtonInteractionType8);
		case 8:
			return ToExamPromptType(TuningActor->ButtonInteractionType9);
		case 9:
			return ToExamPromptType(TuningActor->ButtonInteractionType10);
		default:
			break;
		}
	}

	static const ECampusLoop1ExamPromptType DefaultPromptTypes[CampusLoop1ButtonCount] =
	{
		ECampusLoop1ExamPromptType::Click,
		ECampusLoop1ExamPromptType::Hold,
		ECampusLoop1ExamPromptType::Drag,
		ECampusLoop1ExamPromptType::Click,
		ECampusLoop1ExamPromptType::Hold,
		ECampusLoop1ExamPromptType::Drag,
		ECampusLoop1ExamPromptType::Click,
		ECampusLoop1ExamPromptType::Hold,
		ECampusLoop1ExamPromptType::Drag,
		ECampusLoop1ExamPromptType::Click
	};

	return DefaultPromptTypes[FMath::Clamp(ButtonIndex, 0, CampusLoop1ButtonCount - 1)];
}

FVector2D UCampusLoop1ExamWidget::GetButtonCenterPosition(int32 ButtonIndex) const
{
	if (const UCanvasPanelSlot* ButtonSlot = GetButtonSlot(ButtonIndex))
	{
		return ButtonSlot->GetPosition();
	}

	return GetFallbackButtonPosition(ButtonIndex);
}

FVector2D UCampusLoop1ExamWidget::GetDragTargetPosition(int32 ButtonIndex) const
{
	FVector2D NormalizedPosition = FVector2D(0.5f, 0.5f);
	if (const ACampusLoop1ExamTuningActor* TuningActor = FindLoop1ExamTuningActor(GetWorld()))
	{
		switch (ButtonIndex)
		{
		case 0:
			NormalizedPosition = TuningActor->DragTargetPosition1;
			break;
		case 1:
			NormalizedPosition = TuningActor->DragTargetPosition2;
			break;
		case 2:
			NormalizedPosition = TuningActor->DragTargetPosition3;
			break;
		case 3:
			NormalizedPosition = TuningActor->DragTargetPosition4;
			break;
		case 4:
			NormalizedPosition = TuningActor->DragTargetPosition5;
			break;
		case 5:
			NormalizedPosition = TuningActor->DragTargetPosition6;
			break;
		case 6:
			NormalizedPosition = TuningActor->DragTargetPosition7;
			break;
		case 7:
			NormalizedPosition = TuningActor->DragTargetPosition8;
			break;
		case 8:
			NormalizedPosition = TuningActor->DragTargetPosition9;
			break;
		case 9:
			NormalizedPosition = TuningActor->DragTargetPosition10;
			break;
		default:
			break;
		}
	}
	else
	{
		const FVector2D DefaultButtonPosition = GetFallbackButtonPosition(ButtonIndex);
		const FVector2D ViewportSize = GetSlateViewportSize();
		const FVector2D ViewportCenter = ViewportSize * 0.5f;
		FVector2D Direction = ViewportCenter - DefaultButtonPosition;
		if (Direction.IsNearlyZero())
		{
			Direction = FVector2D(1.0f, 0.0f);
		}
		Direction.Normalize();

		const FVector2D FallbackTargetPosition = DefaultButtonPosition + Direction * 120.0f;
		NormalizedPosition = FVector2D(
			FMath::Clamp(FallbackTargetPosition.X / ViewportSize.X, 0.0f, 1.0f),
			FMath::Clamp(FallbackTargetPosition.Y / ViewportSize.Y, 0.0f, 1.0f));
	}

	NormalizedPosition.X = FMath::Clamp(NormalizedPosition.X, 0.0f, 1.0f);
	NormalizedPosition.Y = FMath::Clamp(NormalizedPosition.Y, 0.0f, 1.0f);

	const FVector2D SlateViewportSize = GetSlateViewportSize();
	return FVector2D(NormalizedPosition.X * SlateViewportSize.X, NormalizedPosition.Y * SlateViewportSize.Y);
}

FVector2D UCampusLoop1ExamWidget::GetDragTargetOffset(int32 ButtonIndex) const
{
	const FVector2D ButtonPosition = GetButtonCenterPosition(ButtonIndex);
	return GetDragTargetPosition(ButtonIndex) - ButtonPosition;
}

FVector2D UCampusLoop1ExamWidget::GetSlateViewportSize() const
{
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

	return ViewportScale > 0.0f ? (ViewportSize / ViewportScale) : ViewportSize;
}

FVector2D UCampusLoop1ExamWidget::GetMousePositionInViewport() const
{
	if (const UWorld* World = GetWorld())
	{
		return UWidgetLayoutLibrary::GetMousePositionOnViewport(World);
	}

	return FVector2D::ZeroVector;
}

bool UCampusLoop1ExamWidget::CanInteractWithButton(int32 ButtonIndex) const
{
	return bRunning
		&& !bShowingOutcome
		&& !bWaitingForNextPrompt
		&& !bPromptPreviewActive
		&& ButtonIndex != INDEX_NONE
		&& ButtonIndex == ExpectedButton;
}

bool UCampusLoop1ExamWidget::HasReachedDragTarget() const
{
	if (!bDragActive)
	{
		return false;
	}

	const FVector2D TargetOffset = ActiveDragTargetOffset.IsNearlyZero() ? GetDragTargetOffset(PressedButtonIndex) : ActiveDragTargetOffset;
	const float TargetDistance = TargetOffset.Size();
	if (TargetDistance <= 0.0f)
	{
		return false;
	}

	const FVector2D TargetDirection = TargetOffset / TargetDistance;
	const FVector2D MouseOffset = LastMousePosition - DragStartPosition;
	const float ForwardDistance = FVector2D::DotProduct(MouseOffset, TargetDirection);
	const float ClampedDistance = FMath::Clamp(ForwardDistance, 0.0f, TargetDistance);
	const FVector2D ButtonCenterPosition = DragStartPosition + TargetDirection * ClampedDistance;
	const FVector2D TargetPosition = DragStartPosition + TargetOffset;

	return FVector2D::Distance(ButtonCenterPosition, TargetPosition) <= CampusLoop1DragTargetTolerance;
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
		case 6:
			NormalizedPosition = TuningActor->ButtonPosition7;
			break;
		case 7:
			NormalizedPosition = TuningActor->ButtonPosition8;
			break;
		case 8:
			NormalizedPosition = TuningActor->ButtonPosition9;
			break;
		case 9:
			NormalizedPosition = TuningActor->ButtonPosition10;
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
			FVector2D(0.86f, 0.07f),
			FVector2D(0.05f, 0.57f),
			FVector2D(0.32f, 0.57f),
			FVector2D(0.59f, 0.57f),
			FVector2D(0.86f, 0.57f),
			FVector2D(0.18f, 0.82f),
			FVector2D(0.73f, 0.82f)
		};

		NormalizedPosition = DefaultPositions[FMath::Clamp(ButtonIndex, 0, CampusLoop1ButtonCount - 1)];
	}

	NormalizedPosition.X = FMath::Clamp(NormalizedPosition.X, 0.0f, 1.0f);
	NormalizedPosition.Y = FMath::Clamp(NormalizedPosition.Y, 0.0f, 1.0f);

	const FVector2D SlateViewportSize = GetSlateViewportSize();
	return FVector2D(NormalizedPosition.X * SlateViewportSize.X, NormalizedPosition.Y * SlateViewportSize.Y);
}
