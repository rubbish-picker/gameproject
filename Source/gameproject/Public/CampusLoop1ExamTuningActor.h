#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusLoop1ExamTuningActor.generated.h"

UENUM(BlueprintType)
enum class ECampusLoop1ConfiguredInteractionType : uint8
{
	Click UMETA(DisplayName = "Click"),
	Hold UMETA(DisplayName = "Hold"),
	Drag UMETA(DisplayName = "Drag")
};

UCLASS()
class GAMEPROJECT_API ACampusLoop1ExamTuningActor : public AActor
{
	GENERATED_BODY()

public:
	ACampusLoop1ExamTuningActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "3.0"))
	float PreviewLeadSeconds = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "1.0", UIMin = "1.0", UIMax = "4.0"))
	float PreviewStartScale = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "2.0"))
	float HoldRequiredSeconds = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "10.0", UIMin = "10.0", UIMax = "400.0"))
	float DragRequiredDistance = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "2.0"))
	float HoldRequiredSeconds1 = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "2.0"))
	float HoldRequiredSeconds2 = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "2.0"))
	float HoldRequiredSeconds3 = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "2.0"))
	float HoldRequiredSeconds4 = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "2.0"))
	float HoldRequiredSeconds5 = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "2.0"))
	float HoldRequiredSeconds6 = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "2.0"))
	float HoldRequiredSeconds7 = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "2.0"))
	float HoldRequiredSeconds8 = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "2.0"))
	float HoldRequiredSeconds9 = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.1", UIMin = "0.1", UIMax = "2.0"))
	float HoldRequiredSeconds10 = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning")
	ECampusLoop1ConfiguredInteractionType ButtonInteractionType1 = ECampusLoop1ConfiguredInteractionType::Click;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning")
	ECampusLoop1ConfiguredInteractionType ButtonInteractionType2 = ECampusLoop1ConfiguredInteractionType::Click;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning")
	ECampusLoop1ConfiguredInteractionType ButtonInteractionType3 = ECampusLoop1ConfiguredInteractionType::Click;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning")
	ECampusLoop1ConfiguredInteractionType ButtonInteractionType4 = ECampusLoop1ConfiguredInteractionType::Drag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning")
	ECampusLoop1ConfiguredInteractionType ButtonInteractionType5 = ECampusLoop1ConfiguredInteractionType::Drag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning")
	ECampusLoop1ConfiguredInteractionType ButtonInteractionType6 = ECampusLoop1ConfiguredInteractionType::Hold;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning")
	ECampusLoop1ConfiguredInteractionType ButtonInteractionType7 = ECampusLoop1ConfiguredInteractionType::Click;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning")
	ECampusLoop1ConfiguredInteractionType ButtonInteractionType8 = ECampusLoop1ConfiguredInteractionType::Click;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning")
	ECampusLoop1ConfiguredInteractionType ButtonInteractionType9 = ECampusLoop1ConfiguredInteractionType::Hold;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning")
	ECampusLoop1ConfiguredInteractionType ButtonInteractionType10 = ECampusLoop1ConfiguredInteractionType::Drag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition1 = FVector2D(0.30f, 0.30f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition2 = FVector2D(0.70f, 0.30f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition3 = FVector2D(0.50f, 0.70f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition4 = FVector2D(0.30f, 0.30f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition5 = FVector2D(0.70f, 0.30f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition6 = FVector2D(0.50f, 0.70f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition7 = FVector2D(0.30f, 0.30f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition8 = FVector2D(0.70f, 0.30f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition9 = FVector2D(0.50f, 0.60f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition10 = FVector2D(0.30f, 0.80f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D DragTargetPosition1 = FVector2D(0.45f, 0.18f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D DragTargetPosition2 = FVector2D(0.42f, 0.18f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D DragTargetPosition3 = FVector2D(0.69f, 0.18f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D DragTargetPosition4 = FVector2D(0.30f, 0.50f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D DragTargetPosition5 = FVector2D(0.70f, 0.50f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D DragTargetPosition6 = FVector2D(0.42f, 0.68f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D DragTargetPosition7 = FVector2D(0.96f, 0.18f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D DragTargetPosition8 = FVector2D(0.96f, 0.68f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D DragTargetPosition9 = FVector2D(0.28f, 0.93f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D DragTargetPosition10 = FVector2D(0.70f, 0.80f);
};
