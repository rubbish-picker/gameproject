#include "CampusEndingPopupWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/CoreStyle.h"

namespace
{
FSlateFontInfo CampusEndingFont(int32 Size)
{
	return FCoreStyle::GetDefaultFontStyle("Regular", Size);
}
}

UCampusEndingPopupWidget::UCampusEndingPopupWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UCampusEndingPopupWidget::SetEndingText(const FText& InTitleText, const FText& InBodyText)
{
	if (TitleText)
	{
		TitleText->SetText(InTitleText);
	}

	if (BodyText)
	{
		BodyText->SetText(InBodyText);
	}
}

TSharedRef<SWidget> UCampusEndingPopupWidget::RebuildWidget()
{
	CanvasRoot = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CanvasRoot"));
	WidgetTree->RootWidget = CanvasRoot;

	PopupPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PopupPanel"));
	PopupPanel->SetBrushColor(FLinearColor(0.015f, 0.014f, 0.012f, 0.94f));
	if (UCanvasPanelSlot* PanelSlot = CanvasRoot->AddChildToCanvas(PopupPanel))
	{
		PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		PanelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		PanelSlot->SetSize(FVector2D(620.0f, 220.0f));
		PanelSlot->SetPosition(FVector2D::ZeroVector);
	}

	RootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RootBox"));
	PopupPanel->SetContent(RootBox);

	TitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TitleText"));
	TitleText->SetText(FText::FromString(TEXT("恭喜逃离噩梦")));
	TitleText->SetJustification(ETextJustify::Center);
	TitleText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	TitleText->SetFont(CampusEndingFont(34));
	if (UVerticalBoxSlot* TitleSlot = RootBox->AddChildToVerticalBox(TitleText))
	{
		TitleSlot->SetPadding(FMargin(20.0f, 28.0f, 20.0f, 18.0f));
	}

	BodyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("BodyText"));
	BodyText->SetText(FText::FromString(TEXT("你成功穿过了走廊追逐，暂时逃离了这场考试噩梦。")));
	BodyText->SetJustification(ETextJustify::Center);
	BodyText->SetColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.94f, 0.88f, 1.0f)));
	BodyText->SetFont(CampusEndingFont(22));
	BodyText->SetAutoWrapText(true);
	if (UVerticalBoxSlot* BodySlot = RootBox->AddChildToVerticalBox(BodyText))
	{
		BodySlot->SetPadding(FMargin(28.0f, 0.0f, 28.0f, 24.0f));
	}

	return Super::RebuildWidget();
}
