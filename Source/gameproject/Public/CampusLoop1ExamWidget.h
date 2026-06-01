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
class USoundBase;
class UTextBlock;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCampusLoop1ExamWidgetSimpleSignature);

enum class ECampusLoop1ExamPromptType : uint8
{
	Click,
	Hold,
	Drag
};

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

	void SetRetryMode(bool bInRetryMode);
	void SetExamBellSounds(USoundBase* InStartBellSound, USoundBase* InEndBellSound);
	void SetWritingSound(USoundBase* InWritingSound);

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

	UFUNCTION()
	void HandleButtonSevenClicked();

	UFUNCTION()
	void HandleButtonEightClicked();

	UFUNCTION()
	void HandleButtonNineClicked();

	UFUNCTION()
	void HandleButtonTenClicked();

	UFUNCTION()
	void HandleButtonOnePressed();

	UFUNCTION()
	void HandleButtonTwoPressed();

	UFUNCTION()
	void HandleButtonThreePressed();

	UFUNCTION()
	void HandleButtonFourPressed();

	UFUNCTION()
	void HandleButtonFivePressed();

	UFUNCTION()
	void HandleButtonSixPressed();

	UFUNCTION()
	void HandleButtonSevenPressed();

	UFUNCTION()
	void HandleButtonEightPressed();

	UFUNCTION()
	void HandleButtonNinePressed();

	UFUNCTION()
	void HandleButtonTenPressed();

	UFUNCTION()
	void HandleButtonReleased();

	UFUNCTION()
	void HandleStartExamClicked();

	void HandleAnswer(int32 ButtonIndex);
	void HandleButtonPressed(int32 ButtonIndex);
	void CompleteCurrentPrompt();
	void RegisterMistake();
	void CompleteExam();
	void FailExam();
	void BroadcastExamCompleted();
	void BroadcastExamFailed();
	void BeginPromptSequence();
	void UpdateDisplay();
	void ScheduleNextPrompt();
	void ShowPromptPreview();
	void ShowNextPrompt();
	void SetActiveButton(int32 ButtonIndex);
	void UpdatePromptPreview(float InDeltaTime);
	void UpdateHoldInteraction(float InDeltaTime);
	void UpdateDragInteraction();
	void ResetInteractionState();
	void ResetButtonVisuals();
	void UpdateHoldButtonVisual(int32 ButtonIndex, float Progress, bool bShowHoldStyle);
	void CreateDragCues();
	void UpdateDragCueVisibility();
	void UpdateDragCuePlacement();
	void RefreshButtonPlacements();
	UOverlay* CreateExamButton(int32 ButtonIndex);
	UCanvasPanelSlot* GetButtonSlot(int32 ButtonIndex) const;
	float GetPreviewLeadSeconds() const;
	float GetPreviewStartScale() const;
	float GetHoldRequiredSeconds(int32 ButtonIndex) const;
	ECampusLoop1ExamPromptType GetConfiguredPromptType(int32 ButtonIndex) const;
	FVector2D GetButtonCenterPosition(int32 ButtonIndex) const;
	FVector2D GetDragTargetOffset(int32 ButtonIndex) const;
	FVector2D GetDragTargetPosition(int32 ButtonIndex) const;
	FVector2D GetFallbackButtonPosition(int32 ButtonIndex) const;
	FVector2D GetSlateViewportSize() const;
	FVector2D GetMousePositionInViewport() const;
	bool CanInteractWithButton(int32 ButtonIndex) const;
	bool HasReachedDragTarget() const;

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
	TObjectPtr<UButton> StartExamButton;

	UPROPERTY()
	TObjectPtr<UTextBlock> StartExamButtonText;

	UPROPERTY()
	TObjectPtr<USoundBase> StartBellSound;

	UPROPERTY()
	TObjectPtr<USoundBase> EndBellSound;

	UPROPERTY()
	TObjectPtr<USoundBase> WritingSound;

	UPROPERTY()
	TArray<TObjectPtr<UOverlay>> ExamButtonRoots;

	UPROPERTY()
	TArray<TObjectPtr<UButton>> ExamButtons;

	UPROPERTY()
	TArray<TObjectPtr<UBorder>> ExamButtonVisuals;

	UPROPERTY()
	TArray<TObjectPtr<UBorder>> ExamButtonHoldFills;

	UPROPERTY()
	TArray<TObjectPtr<UBorder>> ExamButtonRings;

	UPROPERTY()
	TObjectPtr<UBorder> DragPathLine;

	UPROPERTY()
	TObjectPtr<UOverlay> DragTargetRoot;

	UPROPERTY()
	TObjectPtr<UBorder> DragTargetRing;

	UPROPERTY()
	TObjectPtr<UBorder> DragTargetDot;

	int32 StepCount = 8;
	int32 CurrentStep = 0;
	int32 ExpectedButton = 0;
	int32 PreviewButtonIndex = INDEX_NONE;
	int32 MistakeCount = 0;
	TArray<int32> PromptSequence;
	TArray<ECampusLoop1ExamPromptType> PromptTypes;
	ECampusLoop1ExamPromptType ActivePromptType = ECampusLoop1ExamPromptType::Click;
	float TimeLimitSeconds = 20.0f;
	float RemainingSeconds = 20.0f;
	float PreviewElapsedSeconds = 0.0f;
	float HoldElapsedSeconds = 0.0f;
	float DragDistance = 0.0f;
	int32 PressedButtonIndex = INDEX_NONE;
	FVector2D DragStartPosition = FVector2D::ZeroVector;
	FVector2D ActiveDragTargetOffset = FVector2D::ZeroVector;
	FVector2D LastMousePosition = FVector2D::ZeroVector;
	bool bRunning = false;
	bool bShowingOutcome = false;
	bool bSucceeded = false;
	bool bWaitingForNextPrompt = false;
	bool bPromptPreviewActive = false;
	bool bHoldActive = false;
	bool bDragActive = false;
	bool bExamArmed = false;
	bool bRetryMode = false;
	FTimerHandle OutcomeTimerHandle;
	FTimerHandle PromptTimerHandle;
	FTimerHandle PromptPreviewTimerHandle;
};
