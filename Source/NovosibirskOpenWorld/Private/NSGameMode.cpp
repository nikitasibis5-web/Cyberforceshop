#include "NSGameMode.h"
#include "NSPlayerCharacter.h"
#include "NSCityGenerator.h"
#include "NSOSMImporter.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"

ANSGameMode::ANSGameMode()
{
    DefaultPawnClass = ANSPlayerCharacter::StaticClass();
}

void ANSGameMode::StartPlay()
{
    Super::StartPlay();

    if (UWorld* World = GetWorld())
    {
        const FString OSMPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/Novosibirsk.geojson"));
        const bool bHasOSMData = FPlatformFileManager::Get().GetPlatformFile().FileExists(*OSMPath);

        if (bHasOSMData)
        {
            World->SpawnActor<ANSOSMImporter>(ANSOSMImporter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("No Novosibirsk GeoJSON found. Using procedural placeholder city. Run Tools/DownloadNovosibirskOSM.py to import real map data."));
            World->SpawnActor<ANSCityGenerator>(ANSCityGenerator::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
        }
    }
}
