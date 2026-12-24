#include "NSMissionSubsystem.h"

bool UNSMissionSubsystem::StartMission(FName MissionId, const FText& Title, const TArray<FNSMissionObjective>& Objectives)
{
    if (MissionId.IsNone() || Objectives.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot start a mission without an ID and at least one objective."));
        return false;
    }

    TSet<FName> SeenIds;
    for (const FNSMissionObjective& Objective : Objectives)
    {
        if (Objective.Id.IsNone() || Objective.RequiredCount < 1 || SeenIds.Contains(Objective.Id))
        {
            UE_LOG(LogTemp, Warning, TEXT("Mission '%s' has an invalid or duplicate objective."), *MissionId.ToString());
            return false;
        }
        SeenIds.Add(Objective.Id);
    }

    CurrentMission = FNSMission();
    CurrentMission.Id = MissionId;
    CurrentMission.Title = Title;
    CurrentMission.Objectives = Objectives;

    for (FNSMissionObjective& Objective : CurrentMission.Objectives)
    {
        Objective.CurrentCount = 0;
        Objective.bCompleted = false;
    }

    OnMissionChanged.Broadcast(CurrentMission);
    return true;
}

bool UNSMissionSubsystem::AddObjectiveProgress(FName ObjectiveId, int32 Amount)
{
    if (!HasActiveMission() || ObjectiveId.IsNone() || Amount <= 0)
    {
        return false;
    }

    for (FNSMissionObjective& Objective : CurrentMission.Objectives)
    {
        if (Objective.Id != ObjectiveId || Objective.bCompleted)
        {
            continue;
        }

        Objective.CurrentCount = FMath::Min(Objective.CurrentCount + Amount, Objective.RequiredCount);
        Objective.bCompleted = Objective.CurrentCount >= Objective.RequiredCount;

        bool bAllCompleted = true;
        for (const FNSMissionObjective& Candidate : CurrentMission.Objectives)
        {
            bAllCompleted &= Candidate.bCompleted;
        }
        CurrentMission.bCompleted = bAllCompleted;
        OnMissionChanged.Broadcast(CurrentMission);
        return true;
    }

    return false;
}
