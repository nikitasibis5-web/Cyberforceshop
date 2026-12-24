#include "NSGameMode.h"
#include "NSPlayerCharacter.h"
#include "NSCityGenerator.h"
#include "Engine/World.h"

ANSGameMode::ANSGameMode()
{
    DefaultPawnClass = ANSPlayerCharacter::StaticClass();
}

void ANSGameMode::StartPlay()
{
    Super::StartPlay();

    // Spawn a reproducible greybox city automatically in a fresh level.
    if (UWorld* World = GetWorld())
    {
        if (!World->GetActorOfClass(ANSCityGenerator::StaticClass()))
        {
            World->SpawnActor<ANSCityGenerator>(
                ANSCityGenerator::StaticClass(),
                FVector::ZeroVector,
                FRotator::ZeroRotator
            );
        }
    }
}
