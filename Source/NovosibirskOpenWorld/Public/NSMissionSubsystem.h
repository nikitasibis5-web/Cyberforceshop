#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NSMissionSubsystem.generated.h"

USTRUCT(BlueprintType)
struct FNSMissionObjective
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mission")
    FName Id = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mission")
    FText Description;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mission", meta=(ClampMin="1"))
    int32 RequiredCount = 1;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mission")
    int32 CurrentCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mission")
    bool bCompleted = false;
};

USTRUCT(BlueprintType)
struct FNSMission
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mission")
    FName Id = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mission")
    FText Title;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mission")
    TArray<FNSMissionObjective> Objectives;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mission")
    bool bCompleted = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNSMissionChanged, const FNSMission&, Mission);

/** Lightweight data-driven mission runtime. Designers can drive it from Blueprints. */
UCLASS()
class NOVOSIBIRSKOPENWORLD_API UNSMissionSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintAssignable, Category="Mission")
    FNSMissionChanged OnMissionChanged;

    UFUNCTION(BlueprintCallable, Category="Mission")
    bool StartMission(FName MissionId, const FText& Title, const TArray<FNSMissionObjective>& Objectives);

    UFUNCTION(BlueprintCallable, Category="Mission")
    bool AddObjectiveProgress(FName ObjectiveId, int32 Amount = 1);

    UFUNCTION(BlueprintPure, Category="Mission")
    FNSMission GetCurrentMission() const { return CurrentMission; }

    UFUNCTION(BlueprintPure, Category="Mission")
    bool HasActiveMission() const { return CurrentMission.Id != NAME_None && !CurrentMission.bCompleted; }

private:
    UPROPERTY()
    FNSMission CurrentMission;
};
