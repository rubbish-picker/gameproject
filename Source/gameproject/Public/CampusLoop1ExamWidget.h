#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CampusLoop1ExamWidget.generated.h"

class UButton;
class UBorder;
class UCanvasPanel;
class UCanvasPanelSlot;
class UOverlay;
class UOverlaySlot;
class UProgressBar;
class USizeBox;
class UTextBlock;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCampusLoop1ExamWidgetSimpleSignature);

UCLASS()
class GAMEPROJECT_API UCampusLoop1ExamWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCampusLoop1ExamWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Loop1")
	FCampusLoop1ExamWidgetSimpleSignature OnExamCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Loop1")
	FCampusLoop1ExamWidgetSimpleSignature OnExamFailed;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Loop1")
	void StartExam(int32 InStepCount, float InTimeLimitSeconds);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Loop1")
	void StopExam();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UFUNCTION()
	void HandleButtonOneClicked();

	UFUNCTION()
	void HandleButtonTwoClicked();

	UFUNCTION()
	void HandleButtonThreeClicked();

	UFUNCTION()
	void HandleButtonFourClicked();

	UFUNCTION()
	void HandleButtonFiveClicked();

	UFUNCTION()
	void HandleButtonSixClicked();

	void HandleAnswer(int32 ButtonIndex);
	void CompleteExam();
	void FailExam();
	void BroadcastExamCompleted();
	void BroadcastExamFailed();
	void UpdateDisplay();
	void ScheduleNextPrompt();
	void ShowPromptPreview();
	void ShowNextPrompt();
	void SetActiveButton(int32 ButtonIndex);
	void UpdatePromptPreview(float InDeltaTime);
	void RefreshButtonPlacements();
	UOverlay* CreateExamButton(int32 ButtonIndex);
	UCanvasPanelSlot* GetButtonSlot(int32 ButtonIndex) const;
	float GetPreviewLeadSeconds() const;
	float GetPreviewStartScale() const;
	FVector2D GetFallbackButtonPosition(int32 ButtonIndex) const;

	UPROPERTY()
	TObjectPtr<UCanvasPanel> CanvasRoot;

	UPROPERTY()
	TObjectPtr<UBorder> ExamPanel;

	UPROPERTY()
	TObjectPtr<UVerticalBox> RootBox;

	UPROPERTY()
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY()
	TObjectPtr<UTextBlock> PromptText;

	UPROPERTY()
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY()
	TObjectPtr<UProgressBar> TimeBar;

	UPROPERTY()
	TArray<TObjectPtr<UOverlay>> ExamButtonRoots;

	UPROPERTY()
	TArray<TObjectPtr<UButton>> ExamButtons;

	UPROPERTY()
	TArray<TObjectPtr<UBorder>> ExamButtonVisuals;

	UPROPERTY()
	TArray<TObjectPtr<UBorder>> ExamButtonRings;

	int32 StepCount = 8;
	int32 CurrentStep = 0;
	int32 ExpectedButton = 0;
	int32 PreviewButtonIndex = INDEX_NONE;
	int32 MistakeCount = 0;
	TArray<int32> PromptSequence;
	float TimeLimitSeconds = 20.0f;
	float RemainingSeconds = 20.0f;
	float PreviewElapsedSeconds = 0.0f;
	bool bRunning = false;
	bool bShowingOutcome = false;
	bool bSucceeded = false;
	bool bWaitingForNextPrompt = false;
	bool bPromptPreviewActive = false;
	FTimerHandle OutcomeTimerHandle;
	FTimerHandle PromptTimerHandle;
	FTimerHandle PromptPreviewTimerHandle;
};
