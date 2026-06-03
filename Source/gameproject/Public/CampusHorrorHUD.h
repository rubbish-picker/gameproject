#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CampusHorrorHUD.generated.h"

class ACampusHorrorPlayerCharacter;
class AActor;
class UMaterialInterface;
class UPointLightComponent;
class USceneCaptureComponent2D;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture;
class UTexture2D;
class UTextureRenderTarget2D;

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
	FLinearColor InteractionKeyColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	FLinearColor InteractionKeyBackgroundColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	FLinearColor InteractionKeyBorderColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	FLinearColor NarrationTextColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	float CenterDotSize;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	float InteractionTextVerticalOffset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	float InteractionPromptFloatAmplitude;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	float InteractionPromptPulseSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	float InventoryPromptLeftMargin;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	float InventoryPromptBottomMargin;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	TObjectPtr<UTexture2D> ClassroomKeyIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|HUD")
	float NarrationTextVerticalOffset;

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|HUD")
	void ShowNarration(FText Text, float DurationSeconds, FLinearColor Color, float TextScale = 1.0f);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|HUD")
	void HideNarration();

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|HUD")
	void SetGuideText(FText Text, FLinearColor Color, float VisibleDurationSeconds = 0.0f, float FadeDurationSeconds = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Campus Horror|HUD")
	void ClearGuideText();

	void CacheInventoryIconFromActor(FName ItemId, AActor* SourceActor);

protected:
	virtual void DrawHUD() override;

private:
	void DrawCenteredText(const FString& Text, float Y, const FLinearColor& Color);
	void DrawGuideText();
	void DrawInteractionPrompt(const FString& Text, const FVector2D& Center);
	void DrawInventoryPrompt(const ACampusHorrorPlayerCharacter* PlayerCharacter);
	void DrawTeacherSuspicionMeter();
	UTexture* GetClassroomKeyIconTexture() const;
	void EnsureClassroomKeyPreview();
	void CaptureClassroomKeyIconFromMesh(UStaticMesh* StaticMesh, const TArray<UMaterialInterface*>& Materials, const FBoxSphereBounds& SourceBounds);
	UStaticMesh* FindPreviewStaticMesh(const AActor* SourceActor, TArray<UMaterialInterface*>& OutMaterials, FBoxSphereBounds& OutBounds) const;
	void DrawInventoryKeyIcon(float X, float Y, float Size, const FLinearColor& Color);
	void DrawInventoryPaperIcon(float X, float Y, float Size, const FLinearColor& Color);
	void DrawTeacherSuspicionScreenEffects();
	void DrawKeyIcon(float X, float Y, float Scale, const FLinearColor& Color);
	void DrawPaperIcon(float X, float Y, float Scale, const FLinearColor& Color);
	void DrawEyeIcon(float X, float Y, float Scale, const FLinearColor& Color);
	void DrawRingProgress(float CenterX, float CenterY, float Radius, float Ratio, const FLinearColor& TrackColor, const FLinearColor& FillColor);

	FText ActiveNarrationText;
	FLinearColor ActiveNarrationColor;
	float ActiveNarrationScale = 1.0f;
	FTimerHandle NarrationTimerHandle;

	FText ActiveGuideText;
	FLinearColor ActiveGuideTextColor;
	float GuideTextStartTimeSeconds = -1.0f;
	float GuideTextVisibleDurationSeconds = 0.0f;
	float GuideTextFadeDurationSeconds = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> ClassroomKeyIconRenderTarget;

	bool bClassroomKeyIconCaptured;

	UPROPERTY(Transient)
	TObjectPtr<AActor> IconPreviewActor;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> IconPreviewMeshComponent;

	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> IconPreviewCaptureComponent;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> IconPreviewLightComponent;
};
