#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CampusLoopStateSubsystem.generated.h"

UENUM(BlueprintType)
enum class ECampusLoopState : uint8
{
	Loop1_Normal UMETA(DisplayName = "Loop 1 - Normal Exam"),
	Loop2_StealthChase UMETA(DisplayName = "Loop 2 - Stealth And Chase"),
	Loop3_DreamBreak UMETA(DisplayName = "Loop 3 - Dream Break")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCampusLoopStateChangedSignature, ECampusLoopState, OldState, ECampusLoopState, NewState);

UCLASS()
class GAMEPROJECT_API UCampusLoopStateSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UCampusLoopStateSubsystem();

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Loop")
	FCampusLoopStateChangedSignature OnLoopStateChanged;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Loop")
	ECampusLoopState GetLoopState() const { return CurrentLoopState; }

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Loop")
	int32 GetLoopNumber() const;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Loop")
	void SetLoopState(ECampusLoopState NewState);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Loop")
	void AdvanceLoop();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Loop")
	void ResetToFirstLoop();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Loop")
	bool IsInLoopState(ECampusLoopState State) const { return CurrentLoopState == State; }

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Start Menu")
	bool HasStartedGame() const { return bHasStartedGame; }

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|Start Menu")
	void MarkGameStarted();

private:
	UPROPERTY()
	ECampusLoopState CurrentLoopState;

	UPROPERTY()
	bool bHasStartedGame;
};
