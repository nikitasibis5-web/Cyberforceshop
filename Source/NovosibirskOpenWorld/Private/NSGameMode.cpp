#include "NSGameMode.h"
#include "NSPlayerCharacter.h"

ANSGameMode::ANSGameMode()
{
    DefaultPawnClass = ANSPlayerCharacter::StaticClass();
}
