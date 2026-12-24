#include "NSOSMImporter.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

ANSOSMImporter::ANSOSMImporter()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
}

void ANSOSMImporter::BeginPlay()
{
    Super::BeginPlay();
    const FString AbsolutePath = FPaths::Combine(FPaths::ProjectContentDir(), GeoJSONRelativePath);
    ImportGeoJSON(AbsolutePath);
}

FVector ANSOSMImporter::GeoToLocal(double Longitude, double Latitude) const
{
    constexpr double EarthRadiusMeters = 6378137.0;
    const double LatRadians = FMath::DegreesToRadians(OriginLatitude);
    const double X = (Longitude - OriginLongitude) * PI / 180.0 * EarthRadiusMeters * FMath::Cos(LatRadians);
    const double Y = (Latitude - OriginLatitude) * PI / 180.0 * EarthRadiusMeters;
    return FVector(X * 100.0, Y * 100.0, 0.0);
}

void ANSOSMImporter::ImportGeoJSON(const FString& AbsolutePath)
{
    FString JsonText;
    if (!FFileHelper::LoadFileToString(JsonText, *AbsolutePath))
    {
        UE_LOG(LogTemp, Warning, TEXT("OSM GeoJSON not found: %s. Run Tools/DownloadNovosibirskOSM.py"), *AbsolutePath);
        return;
    }

    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("Could not parse OSM GeoJSON: %s"), *AbsolutePath);
        return;
    }

    const TArray<TSharedPtr<FJsonValue>>* Features = nullptr;
    if (!Root->TryGetArrayField(TEXT("features"), Features) || !Features)
    {
        UE_LOG(LogTemp, Error, TEXT("GeoJSON has no features array."));
        return;
    }

    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube)
    {
        UE_LOG(LogTemp, Error, TEXT("Could not load engine cube mesh."));
        return;
    }

    // Large collision ground keeps the player supported between imported road segments.
    UStaticMeshComponent* Ground = NewObject<UStaticMeshComponent>(this, TEXT("OSMGround"));
    Ground->SetStaticMesh(Cube);
    Ground->SetupAttachment(SceneRoot);
    Ground->SetRelativeLocation(FVector(0, 0, -65));
    Ground->SetRelativeScale3D(FVector(20000.0f, 20000.0f, 1.0f));
    Ground->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Ground->SetMobility(EComponentMobility::Static);
    Ground->RegisterComponent();

    TArray<FVector> RoadVertices;
    TArray<int32> RoadTriangles;
    TArray<FVector> RoadNormals;
    TArray<FVector2D> RoadUVs;
    int32 BuildingCount = 0;
    int32 RoadCount = 0;

    for (const TSharedPtr<FJsonValue>& FeatureValue : *Features)
    {
        const TSharedPtr<FJsonObject> Feature = FeatureValue->AsObject();
        if (!Feature.IsValid()) continue;

        const TSharedPtr<FJsonObject> Properties = Feature->GetObjectField(TEXT("properties"));
        const TSharedPtr<FJsonObject> Geometry = Feature->GetObjectField(TEXT("geometry"));
        if (!Properties.IsValid() || !Geometry.IsValid()) continue;

        const FString Kind = Properties->GetStringField(TEXT("kind"));
        const FString GeometryType = Geometry->GetStringField(TEXT("type"));
        const TArray<TSharedPtr<FJsonValue>>* Coordinates = nullptr;
        if (!Geometry->TryGetArrayField(TEXT("coordinates"), Coordinates) || !Coordinates) continue;

        if (Kind == TEXT("road") && GeometryType == TEXT("LineString"))
        {
            TArray<FVector> Points;
            for (const TSharedPtr<FJsonValue>& PointValue : *Coordinates)
            {
                const TArray<TSharedPtr<FJsonValue>> Pair = PointValue->AsArray();
                if (Pair.Num() >= 2) Points.Add(GeoToLocal(Pair[0]->AsNumber(), Pair[1]->AsNumber()));
            }
            const FString Highway = Properties->GetStringField(TEXT("highway"));
            double WidthMeters = DefaultRoadWidthCm / 100.0;
            if (Highway == TEXT("motorway") || Highway == TEXT("trunk")) WidthMeters = 14.0;
            else if (Highway == TEXT("primary") || Highway == TEXT("primary_link")) WidthMeters = 12.0;
            else if (Highway == TEXT("secondary") || Highway == TEXT("tertiary")) WidthMeters = 10.0;
            else if (Highway == TEXT("service") || Highway == TEXT("living_street")) WidthMeters = 5.0;
            else if (Highway == TEXT("footway") || Highway == TEXT("path") || Highway == TEXT("cycleway")) WidthMeters = 2.5;
            const FString WidthTag = Properties->GetStringField(TEXT("width"));
            if (!WidthTag.IsEmpty())
            {
                const double TaggedWidth = FCString::Atod(*WidthTag);
                if (TaggedWidth >= 1.0 && TaggedWidth <= 40.0) WidthMeters = TaggedWidth;
            }
            const float HalfWidth = FMath::Max(125.0f, static_cast<float>(WidthMeters * 50.0));
            for (int32 I = 0; I + 1 < Points.Num(); ++I)
            {
                FVector A = Points[I];
                FVector B = Points[I + 1];
                FVector Direction = (B - A).GetSafeNormal2D();
                if (Direction.IsNearlyZero()) continue;
                const FVector Side(-Direction.Y, Direction.X, 0.0f);
                const int32 Base = RoadVertices.Num();
                RoadVertices.Add(A + Side * HalfWidth + FVector(0,0,8));
                RoadVertices.Add(B + Side * HalfWidth + FVector(0,0,8));
                RoadVertices.Add(B - Side * HalfWidth + FVector(0,0,8));
                RoadVertices.Add(A - Side * HalfWidth + FVector(0,0,8));
                // Counter-clockwise winding keeps the road surface normal facing upward.
                RoadTriangles.Add(Base); RoadTriangles.Add(Base + 2); RoadTriangles.Add(Base + 1);
                RoadTriangles.Add(Base); RoadTriangles.Add(Base + 3); RoadTriangles.Add(Base + 2);
                RoadNormals.Add(FVector::UpVector); RoadNormals.Add(FVector::UpVector);
                RoadNormals.Add(FVector::UpVector); RoadNormals.Add(FVector::UpVector);
                RoadUVs.Add(FVector2D(0,0)); RoadUVs.Add(FVector2D(1,0));
                RoadUVs.Add(FVector2D(1,1)); RoadUVs.Add(FVector2D(0,1));
            }
            ++RoadCount;
        }
        else if (Kind == TEXT("building") &&
            (GeometryType == TEXT("Polygon") || GeometryType == TEXT("MultiPolygon")) &&
            Coordinates->Num() > 0)
        {
            // OSM multipolygon buildings can contain several outer rings and inner courtyards.
            // This importer currently uses their combined outer bounds for a greybox shell;
            // the source GeoJSON retains all exact rings and holes for a later mesh pass.
            FVector Min(BIG_NUMBER, BIG_NUMBER, 0);
            FVector Max(-BIG_NUMBER, -BIG_NUMBER, 0);
            auto AccumulateRing = [this, &Min, &Max](const TArray<TSharedPtr<FJsonValue>>& Ring)
            {
                for (const TSharedPtr<FJsonValue>& PointValue : Ring)
                {
                    const TArray<TSharedPtr<FJsonValue>> Pair = PointValue->AsArray();
                    if (Pair.Num() < 2) continue;
                    const FVector P = GeoToLocal(Pair[0]->AsNumber(), Pair[1]->AsNumber());
                    Min.X = FMath::Min(Min.X, P.X); Min.Y = FMath::Min(Min.Y, P.Y);
                    Max.X = FMath::Max(Max.X, P.X); Max.Y = FMath::Max(Max.Y, P.Y);
                }
            };
            if (GeometryType == TEXT("Polygon"))
            {
                const TArray<TSharedPtr<FJsonValue>> Rings = (*Coordinates)[0]->AsArray();
                if (Rings.Num() > 0) AccumulateRing(Rings[0]->AsArray());
            }
            else
            {
                for (const TSharedPtr<FJsonValue>& PolygonValue : *Coordinates)
                {
                    const TArray<TSharedPtr<FJsonValue>> Rings = PolygonValue->AsArray();
                    if (Rings.Num() > 0) AccumulateRing(Rings[0]->AsArray());
                }
            }
            if (Min.X == BIG_NUMBER || Max.X == -BIG_NUMBER) continue;
            const FVector Size = Max - Min;
            if (Size.X < 150.0 || Size.Y < 150.0 || Size.X > 50000.0 || Size.Y > 50000.0) continue;

            float Height = DefaultBuildingHeightCm;
            const FString HeightTag = Properties->GetStringField(TEXT("height"));
            const FString LevelsTag = Properties->GetStringField(TEXT("building_levels"));
            if (!HeightTag.IsEmpty())
            {
                const float ParsedMeters = FCString::Atof(*HeightTag);
                if (ParsedMeters >= 2.0f && ParsedMeters <= 250.0f) Height = ParsedMeters * 100.0f;
            }
            else if (!LevelsTag.IsEmpty())
            {
                const int32 Levels = FCString::Atoi(*LevelsTag);
                if (Levels > 0 && Levels < 80) Height = Levels * 320.0f;
            }

            // Build an enterable shell instead of a single solid block.
            // Every component uses the engine cube as a lightweight greybox building part.
            const FVector Center((Min.X + Max.X) * 0.5, (Min.Y + Max.Y) * 0.5, 0.0);
            const float Width = static_cast<float>(Size.X);
            const float Depth = static_cast<float>(Size.Y);
            const float Wall = 24.0f;
            const float FloorHeight = 320.0f;
            const float DoorWidth = FMath::Clamp(FMath::Min(Width, Depth) * 0.22f, 100.0f, 180.0f);
            const float DoorHeight = 220.0f;
            const int32 FloorCount = FMath::Clamp(FMath::FloorToInt(Height / FloorHeight), 1, 80);

            auto AddBuildingPart = [this, Cube](const FVector& LocalLocation, const FVector& Dimensions, const TCHAR* PartName)
            {
                UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, PartName);
                Part->SetStaticMesh(Cube);
                Part->SetupAttachment(SceneRoot);
                Part->SetRelativeLocation(LocalLocation);
                Part->SetRelativeScale3D(Dimensions / 100.0f);
                Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
                Part->SetMobility(EComponentMobility::Static);
                Part->RegisterComponent();
            };

            // Ground floor and upper floor slabs leave walkable interior space.
            for (int32 Floor = 0; Floor < FloorCount; ++Floor)
            {
                const float Z = Floor * FloorHeight;
                AddBuildingPart(Center + FVector(0, 0, Z - 10.0f),
                    FVector(Width, Depth, 20.0f), TEXT("InteriorFloor"));
            }

            // Roof closes the top of the building.
            AddBuildingPart(Center + FVector(0, 0, Height),
                FVector(Width, Depth, Wall), TEXT("BuildingRoof"));

            // Rear wall and two side walls.
            AddBuildingPart(Center + FVector(0, Depth * 0.5f, Height * 0.5f),
                FVector(Width, Wall, Height), TEXT("RearWall"));
            AddBuildingPart(Center + FVector(-Width * 0.5f, 0, Height * 0.5f),
                FVector(Wall, Depth, Height), TEXT("LeftWall"));
            AddBuildingPart(Center + FVector(Width * 0.5f, 0, Height * 0.5f),
                FVector(Wall, Depth, Height), TEXT("RightWall"));

            // Front facade has a permanent entrance opening at street level.
            const float SidePanelWidth = FMath::Max(0.0f, (Width - DoorWidth) * 0.5f);
            if (SidePanelWidth > 5.0f)
            {
                AddBuildingPart(Center + FVector(-(DoorWidth + SidePanelWidth) * 0.5f, -Depth * 0.5f, Height * 0.5f),
                    FVector(SidePanelWidth, Wall, Height), TEXT("FrontWallLeft"));
                AddBuildingPart(Center + FVector((DoorWidth + SidePanelWidth) * 0.5f, -Depth * 0.5f, Height * 0.5f),
                    FVector(SidePanelWidth, Wall, Height), TEXT("FrontWallRight"));
            }
            if (Height > DoorHeight)
            {
                AddBuildingPart(Center + FVector(0, -Depth * 0.5f, DoorHeight + (Height - DoorHeight) * 0.5f),
                    FVector(DoorWidth, Wall, Height - DoorHeight), TEXT("EntranceLintel"));
            }

            // Simple walkable stair flights connect the generated interior levels.
            if (FloorCount > 1 && Width > 700.0f && Depth > 700.0f)
            {
                constexpr int32 StepsPerFlight = 12;
                const float StepRun = FMath::Min(75.0f, (Width - 400.0f) / StepsPerFlight);
                const float StairDepth = FMath::Min(150.0f, Depth * 0.25f);
                for (int32 Floor = 0; Floor < FloorCount - 1; ++Floor)
                {
                    for (int32 Step = 0; Step < StepsPerFlight; ++Step)
                    {
                        const float Rise = FloorHeight / StepsPerFlight;
                        const float StepHeight = Rise * (Step + 1);
                        const float X = -Width * 0.5f + 200.0f + StepRun * (Step + 0.5f);
                        const float Y = Depth * 0.5f - StairDepth * 0.5f - 100.0f;
                        AddBuildingPart(Center + FVector(X, Y, Floor * FloorHeight + StepHeight * 0.5f),
                            FVector(StepRun + 4.0f, StairDepth, StepHeight), TEXT("InteriorStairStep"));
                    }
                }
            }

            ++BuildingCount;
        }
    }

    if (RoadVertices.Num() > 0)
    {
        UProceduralMeshComponent* Roads = NewObject<UProceduralMeshComponent>(this, TEXT("OSMRoadNetwork"));
        Roads->SetupAttachment(SceneRoot);
        Roads->RegisterComponent();
        TArray<FLinearColor> Colors;
        TArray<FProcMeshTangent> Tangents;
        Roads->CreateMeshSection_LinearColor(0, RoadVertices, RoadTriangles, RoadNormals, RoadUVs, Colors, Tangents, true);
        Roads->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    }

    UE_LOG(LogTemp, Display, TEXT("OSM import complete: %d road ways, %d building footprints."), RoadCount, BuildingCount);
}
