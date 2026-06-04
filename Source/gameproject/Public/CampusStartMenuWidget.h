#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CampusStartMenuWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCampusStartMenuStartGame);

UCLASS()
class GAMEPROJECT_API UCampusStartMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCampusStartMenuWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable, Category = "Campus Horror|Start Menu")
	FOnCampusStartMenuStartGame OnStartGame;

	void BuildStartMenu();

protected:
	virtual void NativeConstruct() override;

private:
	UFUNCTION()
	void HandleStartClicked();

	UFUNCTION()
	void HandleSettingsClicked();

	UFUNCTION()
	void HandleExitClicked();

	UTexture2D* LoadTexture(const TCHAR* TexturePath) const;
	void AddFullScreenImage(class UCanvasPanel* Canvas, UTexture2D* Texture, int32 ZOrder) const;
	class UButton* AddHotspotButton(class UCanvasPanel* Canvas, const FVector2D& Position, const FVector2D& Size, int32 ZOrder) const;
};
