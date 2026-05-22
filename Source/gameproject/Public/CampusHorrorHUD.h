#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CampusHorrorHUD.generated.h"

UCLASS()
class GAMEPROJECT_API ACampusHorrorHUD : public AHUD
{
	GENERATED_BODY()

public:
	ACampusHorrorHUD();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	bool bDrawCenterDot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	FLinearColor CenterDotColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	FLinearColor InteractionTextColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	FLinearColor NarrationTextColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	float CenterDotSize;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	float InteractionTextVerticalOffset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	float NarrationTextVerticalOffset;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|HUD")
	void ShowNarration(FText Text, float DurationSeconds, FLinearColor Color);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|HUD")
	void HideNarration();

protected:
	virtual void DrawHUD() override;

private:
	void DrawCenteredText(const FString& Text, float Y, const FLinearColor& Color);

	FText ActiveNarrationText;
	FLinearColor ActiveNarrationColor;
	FTimerHandle NarrationTimerHandle;
};
