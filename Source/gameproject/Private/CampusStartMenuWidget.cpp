#include "CampusStartMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
const TCHAR* CampusStartMenuBackgroundPath = TEXT("/Game/start/T_Start_Background.T_Start_Background");
const TCHAR* CampusStartMenuStartPath = TEXT("/Game/start/T_Start_ButtonStart.T_Start_ButtonStart");
const TCHAR* CampusStartMenuSettingsPath = TEXT("/Game/start/T_Start_ButtonSettings.T_Start_ButtonSettings");
const TCHAR* CampusStartMenuExitPath = TEXT("/Game/start/T_Start_ButtonExit.T_Start_ButtonExit");

const FVector2D CampusStartMenuReferenceSize(1440.0f, 800.0f);
const FVector2D CampusStartButtonPosition(270.0f, 250.0f);
const FVector2D CampusSettingsButtonPosition(280.0f, 345.0f);
const FVector2D CampusExitButtonPosition(280.0f, 438.0f);
const FVector2D CampusButtonSize(205.0f, 75.0f);
}

UCampusStartMenuWidget::UCampusStartMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UCampusStartMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BuildStartMenu();
}

void UCampusStartMenuWidget::BuildStartMenu()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("StartMenuWidgetTree"));
	}
	if (!WidgetTree)
	{
		return;
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("StartMenuCanvas"));
	WidgetTree->RootWidget = RootCanvas;
	if (!RootCanvas)
	{
		return;
	}

	AddFullScreenImage(RootCanvas, LoadTexture(CampusStartMenuBackgroundPath), 0);
	AddFullScreenImage(RootCanvas, LoadTexture(CampusStartMenuStartPath), 1);
	AddFullScreenImage(RootCanvas, LoadTexture(CampusStartMenuSettingsPath), 2);
	AddFullScreenImage(RootCanvas, LoadTexture(CampusStartMenuExitPath), 3);

	if (UButton* StartButton = AddHotspotButton(RootCanvas, CampusStartButtonPosition, CampusButtonSize, 10))
	{
		StartButton->OnClicked.AddDynamic(this, &UCampusStartMenuWidget::HandleStartClicked);
	}
	if (UButton* SettingsButton = AddHotspotButton(RootCanvas, CampusSettingsButtonPosition, CampusButtonSize, 10))
	{
		SettingsButton->OnClicked.AddDynamic(this, &UCampusStartMenuWidget::HandleSettingsClicked);
	}
	if (UButton* ExitButton = AddHotspotButton(RootCanvas, CampusExitButtonPosition, CampusButtonSize, 10))
	{
		ExitButton->OnClicked.AddDynamic(this, &UCampusStartMenuWidget::HandleExitClicked);
	}
}

void UCampusStartMenuWidget::HandleStartClicked()
{
	OnStartGame.Broadcast();
}

void UCampusStartMenuWidget::HandleSettingsClicked()
{
}

void UCampusStartMenuWidget::HandleExitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

UTexture2D* UCampusStartMenuWidget::LoadTexture(const TCHAR* TexturePath) const
{
	return TexturePath ? LoadObject<UTexture2D>(nullptr, TexturePath) : nullptr;
}

void UCampusStartMenuWidget::AddFullScreenImage(UCanvasPanel* Canvas, UTexture2D* Texture, int32 ZOrder) const
{
	if (!Canvas || !WidgetTree || !Texture)
	{
		return;
	}

	UImage* Image = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	if (!Image)
	{
		return;
	}

	Image->SetBrushFromTexture(Texture, true);
	Image->SetColorAndOpacity(FLinearColor::White);
	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Image))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		CanvasSlot->SetOffsets(FMargin(0.0f));
		CanvasSlot->SetZOrder(ZOrder);
	}
}

UButton* UCampusStartMenuWidget::AddHotspotButton(UCanvasPanel* Canvas, const FVector2D& Position, const FVector2D& Size, int32 ZOrder) const
{
	if (!Canvas || !WidgetTree)
	{
		return nullptr;
	}

	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	if (!Button)
	{
		return nullptr;
	}

	FButtonStyle TransparentStyle = Button->GetStyle();
	TransparentStyle.Normal.TintColor = FSlateColor(FLinearColor::Transparent);
	TransparentStyle.Hovered.TintColor = FSlateColor(FLinearColor(1.0f, 0.35f, 0.55f, 0.10f));
	TransparentStyle.Pressed.TintColor = FSlateColor(FLinearColor(1.0f, 0.35f, 0.55f, 0.18f));
	Button->SetStyle(TransparentStyle);

	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Button))
	{
		const FVector2D NormalizedPosition(Position.X / CampusStartMenuReferenceSize.X, Position.Y / CampusStartMenuReferenceSize.Y);
		const FVector2D NormalizedSize(Size.X / CampusStartMenuReferenceSize.X, Size.Y / CampusStartMenuReferenceSize.Y);
		CanvasSlot->SetAnchors(FAnchors(NormalizedPosition.X, NormalizedPosition.Y, NormalizedPosition.X + NormalizedSize.X, NormalizedPosition.Y + NormalizedSize.Y));
		CanvasSlot->SetOffsets(FMargin(0.0f));
		CanvasSlot->SetZOrder(ZOrder);
	}
	return Button;
}
