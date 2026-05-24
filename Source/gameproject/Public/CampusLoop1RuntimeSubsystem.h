#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CampusLoop1RuntimeSubsystem.generated.h"

class UCampusLoop1ExamWidget;

UCLASS()
class GAMEPROJECT_API UCampusLoop1RuntimeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	UFUNCTION()
	void StartExam();

	UFUNCTION()
	void HandleExamCompleted();

	UFUNCTION()
	void HandleExamFailed();

	bool ShouldRunInWorld(const UWorld& InWorld) const;
	void ResetPlayerToLoopStart() const;
	void ApplyLoop2State() const;
	void RestoreGameInput() const;

	UPROPERTY()
	TObjectPtr<UCampusLoop1ExamWidget> ActiveWidget;

	bool bStarted = false;
};
