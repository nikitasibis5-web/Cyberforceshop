#include "NSCityGenerator.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ANSCityGenerator::ANSCityGenerator()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
}

void ANSCityGenerator::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    ClearGenerated();

    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube) return;

    const float HalfExtent = (BlocksPerSide * BlockSize) * 0.5f;
    const float TotalSize = BlocksPerSide * BlockSize + (BlocksPerSide + 1) * RoadWidth;

    auto SpawnBox = [this, Cube](FVector Location, FVector Dimensions, FLinearColor Tint, bool bCollision)
    {
        UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetupAttachment(SceneRoot);
        Mesh->SetRelativeLocation(Location);
        Mesh->SetRelativeScale3D(Dimensions / 100.0f);
        Mesh->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
        Mesh->SetMobility(EComponentMobility::Static);
        Mesh->RegisterComponent();
        Mesh->SetVectorParameterValueOnMaterials(TEXT("Tint"), FVector(Tint));
        Mesh->SetGenerateOverlapEvents(false);
    };

    // A simple grey ground plane and a readable first street grid.
    SpawnBox(FVector(0, 0, -70), FVector(TotalSize + 500, TotalSize + 500, 100), FLinearColor(0.12f,0.15f,0.14f), true);

    for (int32 I = 0; I <= BlocksPerSide; ++I)
    {
        const float Offset = -HalfExtent + I * (BlockSize + RoadWidth) - RoadWidth * 0.5f;
        SpawnBox(FVector(Offset, 0, -12), FVector(RoadWidth, TotalSize, 20), FLinearColor(0.09f,0.10f,0.11f), true);
        SpawnBox(FVector(0, Offset, -11), FVector(TotalSize, RoadWidth, 20), FLinearColor(0.09f,0.10f,0.11f), true);
    }

    FRandomStream Random(RandomSeed);
    for (int32 X = 0; X < BlocksPerSide; ++X)
    {
        for (int32 Y = 0; Y < BlocksPerSide; ++Y)
        {
            const float CenterX = -HalfExtent + RoadWidth + X * (BlockSize + RoadWidth) + BlockSize * 0.5f;
            const float CenterY = -HalfExtent + RoadWidth + Y * (BlockSize + RoadWidth) + BlockSize * 0.5f;
            const int32 BuildingCount = Random.RandRange(2, 5);

            for (int32 B = 0; B < BuildingCount; ++B)
            {
                const float Width = Random.FRandRange(130.0f, 310.0f);
                const float Depth = Random.FRandRange(130.0f, 310.0f);
                const float Height = Random.FRandRange(350.0f, 1800.0f);
                const float LocalX = Random.FRandRange(-BlockSize * 0.32f, BlockSize * 0.32f);
                const float LocalY = Random.FRandRange(-BlockSize * 0.32f, BlockSize * 0.32f);
                const FLinearColor BuildingColor(
                    Random.FRandRange(0.22f, 0.55f),
                    Random.FRandRange(0.24f, 0.52f),
                    Random.FRandRange(0.28f, 0.58f));
                SpawnBox(FVector(CenterX + LocalX, CenterY + LocalY, Height * 0.5f),
                    FVector(Width, Depth, Height), BuildingColor, true);
            }
        }
    }
}

void ANSCityGenerator::ClearGenerated()
{
    TArray<USceneComponent*> Children;
    SceneRoot->GetChildrenComponents(false, Children);
    for (USceneComponent* Child : Children)
    {
        if (Child)
        {
            Child->DestroyComponent();
        }
    }
}

void ANSCityGenerator::AddCube(const FVector&, const FVector&, const FLinearColor&, bool)
{
}
