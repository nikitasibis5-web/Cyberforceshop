#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NSCityGenerator.generated.h"

UCLASS()
class NOVOSIBIRSKOPENWORLD_API ANSCityGenerator : public AActor
{
    GENERATED_BODY()

public:
    ANSCityGenerator();
    virtual void OnConstruction(const FTransform& Transform) override;

protected:
    UPROPERTY(EditAnywhere, Category="City", meta=(ClampMin="1", ClampMax="20"))
    int32 BlocksPerSide = 7;

    UPROPERTY(EditAnywhere, Category="City")
    float BlockSize = 1000.0f;

    UPROPERTY(EditAnywhere, Category="City")
    float RoadWidth = 180.0f;

    UPROPERTY(EditAnywhere, Category="City")
    int32 RandomSeed = 1975;

private:
    UPROPERTY()
    class USceneComponent* SceneRoot;

    void ClearGenerated();
    void AddCube(const FVector& Location, const FVector& Scale, const FLinearColor& Color, bool bCollision);
};
