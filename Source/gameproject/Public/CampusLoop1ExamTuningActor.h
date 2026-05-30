#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusLoop1ExamTuningActor.generated.h"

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
	float DragRequiredDistance = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition1 = FVector2D(0.05f, 0.07f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition2 = FVector2D(0.32f, 0.07f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition3 = FVector2D(0.59f, 0.07f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition4 = FVector2D(0.05f, 0.57f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition5 = FVector2D(0.32f, 0.57f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campus Horror|Loop1 Tuning", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	FVector2D ButtonPosition6 = FVector2D(0.59f, 0.57f);
};
