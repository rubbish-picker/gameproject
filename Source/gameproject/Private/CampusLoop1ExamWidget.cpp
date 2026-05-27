#include "CampusLoop1ExamWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Input/Reply.h"
#include "Styling/CoreStyle.h"

namespace
{
FSlateFontInfo CampusExamFont(int32 Size)
{
	return FCoreStyle::GetDefaultFontStyle("Regular", Size);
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

	TopLeftButton = CreateCornerButton(0);
	TopRightButton = CreateCornerButton(1);
	BottomRightButton = CreateCornerButton(2);
	BottomLeftButton = CreateCornerButton(3);

	UpdateDisplay();
	return Super::RebuildWidget();
}

void UCampusLoop1ExamWidget::StartExam(int32 InStepCount, float InTimeLimitSeconds)
{
	StepCount = FMath::Max(1, InStepCount);
	TimeLimitSeconds = FMath::Max(1.0f, InTimeLimitSeconds);
	RemainingSeconds = TimeLimitSeconds;
	CurrentStep = 0;
	ExpectedButton = 0;
	MistakeCount = 0;
	bRunning = true;
	bShowingOutcome = false;
	bSucceeded = false;
	bWaitingForNextPrompt = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(OutcomeTimerHandle);
		World->GetTimerManager().ClearTimer(PromptTimerHandle);
	}
	ShowNextPrompt();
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
	SetActiveButton(INDEX_NONE);
	UpdateDisplay();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PromptTimerHandle);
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
	SetActiveButton(INDEX_NONE);
	UpdateDisplay();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PromptTimerHandle);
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
		PromptText->SetText(bWaitingForNextPrompt
			? NSLOCTEXT("CampusHorror", "Loop1PromptWaiting", "等待下一个按键")
			: NSLOCTEXT("CampusHorror", "Loop1Prompt", "点击出现的圆形按键"));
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
		World->GetTimerManager().SetTimer(PromptTimerHandle, this, &UCampusLoop1ExamWidget::ShowNextPrompt, 1.5f, false);
	}
	else
	{
		ShowNextPrompt();
	}
}

void UCampusLoop1ExamWidget::ShowNextPrompt()
{
	if (!bRunning || bShowingOutcome)
	{
		return;
	}

	bWaitingForNextPrompt = false;
	ExpectedButton = CurrentStep % 4;
	SetActiveButton(ExpectedButton);
	UpdateDisplay();
}

void UCampusLoop1ExamWidget::SetActiveButton(int32 ButtonIndex)
{
	if (TopLeftButton)
	{
		TopLeftButton->SetVisibility(ButtonIndex == 0 ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
		TopLeftButton->SetIsEnabled(ButtonIndex == 0);
	}
	if (TopRightButton)
	{
		TopRightButton->SetVisibility(ButtonIndex == 1 ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
		TopRightButton->SetIsEnabled(ButtonIndex == 1);
	}
	if (BottomRightButton)
	{
		BottomRightButton->SetVisibility(ButtonIndex == 2 ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
		BottomRightButton->SetIsEnabled(ButtonIndex == 2);
	}
	if (BottomLeftButton)
	{
		BottomLeftButton->SetVisibility(ButtonIndex == 3 ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
		BottomLeftButton->SetIsEnabled(ButtonIndex == 3);
	}
}

UButton* UCampusLoop1ExamWidget::CreateCornerButton(int32 ButtonIndex)
{
	static const FLinearColor ButtonColors[] =
	{
		FLinearColor(0.96f, 0.08f, 0.12f, 1.0f),
		FLinearColor(0.08f, 0.62f, 1.0f, 1.0f),
		FLinearColor(0.15f, 0.92f, 0.28f, 1.0f),
		FLinearColor(1.0f, 0.78f, 0.08f, 1.0f)
	};

	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetStyle(FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"));
	UTextBlock* ButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ButtonText->SetText(FText::FromString(TEXT("●")));
	ButtonText->SetJustification(ETextJustify::Center);
	ButtonText->SetColorAndOpacity(FSlateColor(ButtonColors[FMath::Clamp(ButtonIndex, 0, 3)]));
	ButtonText->SetFont(CampusExamFont(86));

	USizeBox* ButtonSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ButtonSize->SetWidthOverride(96.0f);
	ButtonSize->SetHeightOverride(96.0f);
	ButtonSize->AddChild(ButtonText);
	Button->AddChild(ButtonSize);

	if (UCanvasPanelSlot* ButtonSlot = CanvasRoot->AddChildToCanvas(Button))
	{
		const bool bRight = ButtonIndex == 1 || ButtonIndex == 2;
		const bool bBottom = ButtonIndex == 2 || ButtonIndex == 3;
		ButtonSlot->SetAnchors(FAnchors(bRight ? 1.0f : 0.0f, bBottom ? 1.0f : 0.0f));
		ButtonSlot->SetAlignment(FVector2D(bRight ? 1.0f : 0.0f, bBottom ? 1.0f : 0.0f));
		ButtonSlot->SetPosition(FVector2D(bRight ? -64.0f : 64.0f, bBottom ? -64.0f : 64.0f));
		ButtonSlot->SetSize(FVector2D(96.0f, 96.0f));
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
	default:
		break;
	}

	Button->SetVisibility(ESlateVisibility::Hidden);
	Button->SetIsEnabled(false);
	return Button;
}
