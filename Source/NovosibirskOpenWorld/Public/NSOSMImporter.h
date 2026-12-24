#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NSOSMImporter.generated.h"

UCLASS()
class NOVOSIBIRSKOPENWORLD_API ANSOSMImporter : public AActor
{
    GENERATED_BODY()

public:
    ANSOSMImporter();
    virtual void BeginPlay() override;

protected:
    UPROPERTY(EditAnywhere, Category="OpenStreetMap")
    FString GeoJSONRelativePath = TEXT("Data/Novosibirsk.geojson");

    UPROPERTY(EditAnywhere, Category="OpenStreetMap")
    double OriginLatitude = 55.0302;

    UPROPERTY(EditAnywhere, Category="OpenStreetMap")
    double OriginLongitude = 82.9204;

    UPROPERTY(EditAnywhere, Category="OpenStreetMap")
    float DefaultRoadWidthCm = 800.0f;

    UPROPERTY(EditAnywhere, Category="OpenStreetMap")
    float DefaultBuildingHeightCm = 900.0f;

private:
    UPROPERTY()
    class USceneComponent* SceneRoot;

    void ImportGeoJSON(const FString& AbsolutePath);
    FVector GeoToLocal(double Longitude, double Latitude) const;
};
