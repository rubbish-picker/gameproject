#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CampusLoop1ExamWidget.generated.h"

class UButton;
class UBorder;
class UCanvasPanel;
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

	void HandleAnswer(int32 ButtonIndex);
	void CompleteExam();
	void FailExam();
	void BroadcastExamCompleted();
	void BroadcastExamFailed();
	void UpdateDisplay();
	void ScheduleNextPrompt();
	void ShowNextPrompt();
	void SetActiveButton(int32 ButtonIndex);
	UButton* CreateCornerButton(int32 ButtonIndex);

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
	TObjectPtr<UButton> TopLeftButton;

	UPROPERTY()
	TObjectPtr<UButton> TopRightButton;

	UPROPERTY()
	TObjectPtr<UButton> BottomRightButton;

	UPROPERTY()
	TObjectPtr<UButton> BottomLeftButton;

	int32 StepCount = 8;
	int32 CurrentStep = 0;
	int32 ExpectedButton = 0;
	int32 MistakeCount = 0;
	float TimeLimitSeconds = 20.0f;
	float RemainingSeconds = 20.0f;
	bool bRunning = false;
	bool bShowingOutcome = false;
	bool bSucceeded = false;
	bool bWaitingForNextPrompt = false;
	FTimerHandle OutcomeTimerHandle;
	FTimerHandle PromptTimerHandle;
};
