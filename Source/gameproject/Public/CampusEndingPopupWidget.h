#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CampusEndingPopupWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UTextBlock;
class UVerticalBox;

UCLASS()
class GAMEPROJECT_API UCampusEndingPopupWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCampusEndingPopupWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Ending")
	void SetEndingText(const FText& InTitleText, const FText& InBodyText);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY()
	TObjectPtr<UCanvasPanel> CanvasRoot;

	UPROPERTY()
	TObjectPtr<UBorder> PopupPanel;

	UPROPERTY()
	TObjectPtr<UVerticalBox> RootBox;

	UPROPERTY()
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY()
	TObjectPtr<UTextBlock> BodyText;
};
