#include "CampusLoop1ExamWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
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
		PanelSlot->SetSize(FVector2D(560.0f, 320.0f));
		PanelSlot->SetPosition(FVector2D::ZeroVector);
	}

	RootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RootBox"));
	ExamPanel->SetContent(RootBox);

	TitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TitleText"));
	TitleText->SetText(NSLOCTEXT("CampusHorror", "Loop1Title", "答题卡"));
	TitleText->SetJustification(ETextJustify::Center);
	TitleText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	TitleText->SetFont(CampusExamFont(36));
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

	ButtonRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ButtonRow"));
	if (UVerticalBoxSlot* ButtonRowSlot = RootBox->AddChildToVerticalBox(ButtonRow))
	{
		ButtonRowSlot->SetPadding(FMargin(24.0f, 8.0f));
	}
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UButton* Button = CreateAnswerButton(Index, FText::AsNumber(Index + 1));
		if (UHorizontalBoxSlot* ButtonSlot = ButtonRow->AddChildToHorizontalBox(Button))
		{
			ButtonSlot->SetPadding(FMargin(8.0f));
		}
	}

	StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StatusText"));
	StatusText->SetJustification(ETextJustify::Center);
	StatusText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	StatusText->SetFont(CampusExamFont(18));
	if (UVerticalBoxSlot* StatusSlot = RootBox->AddChildToVerticalBox(StatusText))
	{
		StatusSlot->SetPadding(FMargin(24.0f, 8.0f, 24.0f, 0.0f));
	}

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
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(OutcomeTimerHandle);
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
	}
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
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::One || Key == EKeys::NumPadOne)
	{
		HandleAnswer(0);
		return FReply::Handled();
	}
	if (Key == EKeys::Two || Key == EKeys::NumPadTwo)
	{
		HandleAnswer(1);
		return FReply::Handled();
	}
	if (Key == EKeys::Three || Key == EKeys::NumPadThree)
	{
		HandleAnswer(2);
		return FReply::Handled();
	}
	if (Key == EKeys::Four || Key == EKeys::NumPadFour)
	{
		HandleAnswer(3);
		return FReply::Handled();
	}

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
	if (!bRunning)
	{
		return;
	}

	if (ButtonIndex != ExpectedButton)
	{
		++MistakeCount;
		CurrentStep = 0;
		ExpectedButton = 0;
		UpdateDisplay();
		return;
	}

	++CurrentStep;
	ExpectedButton = (ExpectedButton + 1) % 4;
	if (CurrentStep >= StepCount)
	{
		CompleteExam();
		return;
	}

	UpdateDisplay();
}

void UCampusLoop1ExamWidget::CompleteExam()
{
	bRunning = false;
	bShowingOutcome = true;
	bSucceeded = true;
	UpdateDisplay();
	if (UWorld* World = GetWorld())
	{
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
	UpdateDisplay();
	if (UWorld* World = GetWorld())
	{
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
		return;
	}

	if (PromptText)
	{
		PromptText->SetText(FText::Format(NSLOCTEXT("CampusHorror", "Loop1Prompt", "下一题：选择 {0}"), FText::AsNumber(ExpectedButton + 1)));
	}
	if (StatusText)
	{
		const FText Status = MistakeCount > 0
			? FText::Format(NSLOCTEXT("CampusHorror", "Loop1StatusWithMistake", "完成度 {0}/{1}  错题 {2}  剩余 {3}秒"),
				FText::AsNumber(CurrentStep),
				FText::AsNumber(StepCount),
				FText::AsNumber(MistakeCount),
				FText::AsNumber(FMath::CeilToInt(FMath::Max(0.0f, RemainingSeconds))))
			: FText::Format(NSLOCTEXT("CampusHorror", "Loop1Status", "完成度 {0}/{1}  剩余 {2}秒"),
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

UButton* UCampusLoop1ExamWidget::CreateAnswerButton(int32 ButtonIndex, const FText& Label)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	UTextBlock* ButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ButtonText->SetText(Label);
	ButtonText->SetJustification(ETextJustify::Center);
	ButtonText->SetFont(CampusExamFont(32));
	Button->AddChild(ButtonText);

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

	return Button;
}
