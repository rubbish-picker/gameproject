#if WITH_DEV_AUTOMATION_TESTS

#include "CampusInventoryComponent.h"
#include "CampusLoopStateSubsystem.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampusLoopStateAutomationTest, "CampusHorror.LoopState.AdvanceSequence", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCampusLoopStateAutomationTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
	TestNotNull(TEXT("Game instance can be constructed"), GameInstance);
	if (!GameInstance)
	{
		return false;
	}

	UCampusLoopStateSubsystem* LoopState = NewObject<UCampusLoopStateSubsystem>(GameInstance);
	TestNotNull(TEXT("Loop state subsystem can be constructed"), LoopState);
	if (!LoopState)
	{
		return false;
	}

	TestEqual(TEXT("Initial loop is Loop 1"), LoopState->GetLoopState(), ECampusLoopState::Loop1_Normal);
	TestEqual(TEXT("Initial loop number is 1"), LoopState->GetLoopNumber(), 1);

	LoopState->AdvanceLoop();
	TestEqual(TEXT("First advance enters Loop 2"), LoopState->GetLoopState(), ECampusLoopState::Loop2_StealthChase);
	TestEqual(TEXT("Loop 2 reports number 2"), LoopState->GetLoopNumber(), 2);

	LoopState->AdvanceLoop();
	TestEqual(TEXT("Second advance enters Loop 3"), LoopState->GetLoopState(), ECampusLoopState::Loop3_DreamBreak);
	TestEqual(TEXT("Loop 3 reports number 3"), LoopState->GetLoopNumber(), 3);

	LoopState->AdvanceLoop();
	TestEqual(TEXT("Loop 3 remains the terminal loop"), LoopState->GetLoopState(), ECampusLoopState::Loop3_DreamBreak);

	LoopState->ResetToFirstLoop();
	TestEqual(TEXT("Reset returns to Loop 1"), LoopState->GetLoopState(), ECampusLoopState::Loop1_Normal);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampusInventoryAutomationTest, "CampusHorror.Inventory.ItemCounts", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCampusInventoryAutomationTest::RunTest(const FString& Parameters)
{
	UCampusInventoryComponent* Inventory = NewObject<UCampusInventoryComponent>();
	TestNotNull(TEXT("Inventory component can be constructed"), Inventory);
	if (!Inventory)
	{
		return false;
	}

	const FName KeyItem(TEXT("ClassroomKey"));
	Inventory->AddItem(KeyItem, 2);
	TestEqual(TEXT("Adding two keys stores count"), Inventory->GetItemCount(KeyItem), 2);
	TestTrue(TEXT("Inventory has one key"), Inventory->HasItem(KeyItem));
	TestTrue(TEXT("Inventory has two keys"), Inventory->HasItem(KeyItem, 2));
	TestFalse(TEXT("Inventory does not have three keys"), Inventory->HasItem(KeyItem, 3));

	TestTrue(TEXT("Removing one key succeeds"), Inventory->RemoveItem(KeyItem));
	TestEqual(TEXT("One key remains"), Inventory->GetItemCount(KeyItem), 1);
	TestFalse(TEXT("Removing two keys now fails"), Inventory->RemoveItem(KeyItem, 2));

	Inventory->ClearInventory();
	TestEqual(TEXT("Clear removes the item"), Inventory->GetItemCount(KeyItem), 0);
	TestFalse(TEXT("Inventory no longer has the key"), Inventory->HasItem(KeyItem));
	return true;
}

#endif
