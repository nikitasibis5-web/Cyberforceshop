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

    // StartPlay runs once for this world, so one generator is enough.
    if (UWorld* World = GetWorld())
    {
        World->SpawnActor<ANSCityGenerator>(
            ANSCityGenerator::StaticClass(),
            FVector::ZeroVector,
            FRotator::ZeroRotator
        );
    }
}
