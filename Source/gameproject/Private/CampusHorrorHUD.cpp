#include "CampusHorrorHUD.h"

#include "CampusHorrorPlayerCharacter.h"
#include "CampusInteractionTraceComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

ACampusHorrorHUD::ACampusHorrorHUD()
	: bDrawCenterDot(true)
	, CenterDotColor(FLinearColor::White)
	, InteractionTextColor(FLinearColor::White)
	, NarrationTextColor(FLinearColor::White)
	, CenterDotSize(4.0f)
	, InteractionTextVerticalOffset(32.0f)
	, NarrationTextVerticalOffset(120.0f)
	, ActiveNarrationColor(FLinearColor::White)
{
}

void ACampusHorrorHUD::ShowNarration(FText Text, float DurationSeconds, FLinearColor Color)
{
	ActiveNarrationText = Text;
	ActiveNarrationColor = Color;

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
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(NarrationTimerHandle);
	}
}

void ACampusHorrorHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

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
			DrawCenteredText(InteractionText.ToString(), Center.Y + InteractionTextVerticalOffset, InteractionTextColor);
		}
	}

	if (!ActiveNarrationText.IsEmpty())
	{
		DrawCenteredText(ActiveNarrationText.ToString(), Canvas->ClipY - NarrationTextVerticalOffset, ActiveNarrationColor);
	}
}

void ACampusHorrorHUD::DrawCenteredText(const FString& Text, float Y, const FLinearColor& Color)
{
	if (!Canvas || !GEngine || Text.IsEmpty())
	{
		return;
	}

	UFont* Font = GEngine->GetMediumFont();
	float TextWidth = 0.0f;
	float TextHeight = 0.0f;
	GetTextSize(Text, TextWidth, TextHeight, Font, 1.0f);
	DrawText(Text, Color, (Canvas->ClipX - TextWidth) * 0.5f, Y, Font, 1.0f);
}
