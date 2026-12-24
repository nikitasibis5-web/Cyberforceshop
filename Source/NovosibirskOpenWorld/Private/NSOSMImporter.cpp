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
#include "ThirdParty/earcut.hpp"
#include "Algo/Reverse.h"
#include <array>
#include <vector>

namespace
{
    double SignedArea(const TArray<FVector2D>& Points)
    {
        double Area = 0.0;
        for (int32 I = 0; I < Points.Num(); ++I)
        {
            const FVector2D& A = Points[I];
            const FVector2D& B = Points[(I + 1) % Points.Num()];
            Area += A.X * B.Y - B.X * A.Y;
        }
        return Area * 0.5;
    }

    double Cross2D(const FVector2D& A, const FVector2D& B, const FVector2D& C)
    {
        return (B.X - A.X) * (C.Y - A.Y) - (B.Y - A.Y) * (C.X - A.X);
    }

    bool IsInsideTriangle(const FVector2D& P, const FVector2D& A,
                          const FVector2D& B, const FVector2D& C)
    {
        constexpr double Epsilon = 1.e-5;
        return Cross2D(A, B, P) >= -Epsilon &&
               Cross2D(B, C, P) >= -Epsilon &&
               Cross2D(C, A, P) >= -Epsilon;
    }

    // Ear clipping for a simple, non-self-intersecting outer footprint ring.
    // The returned indices reference a counter-clockwise point array.
    bool TriangulateFootprint(TArray<FVector2D>& Points, TArray<int32>& OutTriangles)
    {
        OutTriangles.Reset();
        if (Points.Num() < 3) return false;

        if (FMath::Abs(SignedArea(Points)) < 1.0)
            return false;
        if (SignedArea(Points) < 0.0)
            Algo::Reverse(Points);

        TArray<int32> Remaining;
        Remaining.Reserve(Points.Num());
        for (int32 I = 0; I < Points.Num(); ++I) Remaining.Add(I);

        int32 Guard = Points.Num() * Points.Num();
        while (Remaining.Num() > 3 && Guard-- > 0)
        {
            bool bClipped = false;
            for (int32 I = 0; I < Remaining.Num(); ++I)
            {
                const int32 Prev = Remaining[(I + Remaining.Num() - 1) % Remaining.Num()];
                const int32 Curr = Remaining[I];
                const int32 Next = Remaining[(I + 1) % Remaining.Num()];
                const FVector2D& A = Points[Prev];
                const FVector2D& B = Points[Curr];
                const FVector2D& C = Points[Next];

                if (Cross2D(A, B, C) <= 1.e-5) continue;
                bool bContainsVertex = false;
                for (const int32 Candidate : Remaining)
                {
                    if (Candidate == Prev || Candidate == Curr || Candidate == Next) continue;
                    if (IsInsideTriangle(Points[Candidate], A, B, C))
                    {
                        bContainsVertex = true;
                        break;
                    }
                }
                if (bContainsVertex) continue;

                OutTriangles.Add(Prev);
                OutTriangles.Add(Curr);
                OutTriangles.Add(Next);
                Remaining.RemoveAt(I);
                bClipped = true;
                break;
            }
            if (!bClipped) return false;
        }

        if (Remaining.Num() == 3)
        {
            OutTriangles.Add(Remaining[0]);
            OutTriangles.Add(Remaining[1]);
            OutTriangles.Add(Remaining[2]);
            return true;
        }
        return false;
    }
}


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

    // Entrance nodes are collected before building generation so feature ordering in
    // the GeoJSON file does not affect whether a building receives a real mapped doorway.
    TArray<FVector> EntrancePoints;
    for (const TSharedPtr<FJsonValue>& FeatureValue : *Features)
    {
        const TSharedPtr<FJsonObject> Feature = FeatureValue->AsObject();
        if (!Feature.IsValid()) continue;
        const TSharedPtr<FJsonObject> Props = Feature->GetObjectField(TEXT("properties"));
        const TSharedPtr<FJsonObject> Geo = Feature->GetObjectField(TEXT("geometry"));
        if (!Props.IsValid() || !Geo.IsValid() ||
            Props->GetStringField(TEXT("kind")) != TEXT("entrance") ||
            Geo->GetStringField(TEXT("type")) != TEXT("Point")) continue;
        const TArray<TSharedPtr<FJsonValue>> Point = Geo->GetArrayField(TEXT("coordinates"));
        if (Point.Num() >= 2)
            EntrancePoints.Add(GeoToLocal(Point[0]->AsNumber(), Point[1]->AsNumber()));
    }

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

            // Build each Polygon component with all its rings. Ring zero is the
            // exterior; following rings are courtyard voids (holes).
            TArray<TArray<TArray<TSharedPtr<FJsonValue>>>> PolygonRings;
            if (GeometryType == TEXT("Polygon"))
            {
                TArray<TArray<TSharedPtr<FJsonValue>>> Rings;
                for (const TSharedPtr<FJsonValue>& RingValue : *Coordinates)
                    Rings.Add(RingValue->AsArray());
                PolygonRings.Add(MoveTemp(Rings));
            }
            else
            {
                for (const TSharedPtr<FJsonValue>& PolygonValue : *Coordinates)
                {
                    TArray<TArray<TSharedPtr<FJsonValue>>> Rings;
                    for (const TSharedPtr<FJsonValue>& RingValue : PolygonValue->AsArray())
                        Rings.Add(RingValue->AsArray());
                    if (Rings.Num() > 0) PolygonRings.Add(MoveTemp(Rings));
                }
            }

            for (const TArray<TArray<TSharedPtr<FJsonValue>>>& SourceRings : PolygonRings)
            {
                if (SourceRings.Num() == 0) continue;
                std::vector<std::vector<std::array<double, 2>>> EarcutPolygon;
                TArray<TArray<FVector2D>> MeshRings;
                TArray<FVector2D> Footprint;
                bool bValidExterior = false;
                for (int32 RingIndex = 0; RingIndex < SourceRings.Num(); ++RingIndex)
                {
                    const auto& SourceRing = SourceRings[RingIndex];
                    TArray<FVector2D> Ring;
                    bool bMalformedPoint = false;
                    for (const TSharedPtr<FJsonValue>& PointValue : SourceRing)
                    {
                        if (!PointValue.IsValid() || PointValue->Type != EJson::Array)
                        {
                            bMalformedPoint = true;
                            break;
                        }
                        const TArray<TSharedPtr<FJsonValue>> Pair = PointValue->AsArray();
                        if (Pair.Num() < 2 || !Pair[0].IsValid() || !Pair[1].IsValid() ||
                            Pair[0]->Type != EJson::Number || Pair[1]->Type != EJson::Number)
                        {
                            bMalformedPoint = true;
                            break;
                        }
                        const FVector P = GeoToLocal(Pair[0]->AsNumber(), Pair[1]->AsNumber());
                        const FVector2D Point(P.X, P.Y);
                        if (Ring.Num() == 0 || !Ring.Last().Equals(Point, 1.0))
                            Ring.Add(Point);
                    }
                    if (Ring.Num() > 2 && Ring[0].Equals(Ring.Last(), 1.0)) Ring.Pop();
                    const double Area = Ring.Num() >= 3 ? SignedArea(Ring) : 0.0;
                    const bool bRingValid = !bMalformedPoint && Ring.Num() >= 3 &&
                        FMath::IsFinite(Area) && FMath::Abs(Area) >= 1.0;
                    if (!bRingValid)
                    {
                        // An invalid exterior invalidates the whole component; a malformed
                        // courtyard is ignored rather than turning the footprint inside out.
                        if (RingIndex == 0) break;
                        continue;
                    }
                    if (RingIndex == 0) bValidExterior = true;

                    // Exterior is CCW and accepted interior rings are CW, so facade normals
                    // point outward and courtyard-facing respectively.
                    const bool bShouldBeCCW = MeshRings.Num() == 0;
                    if ((Area > 0.0) != bShouldBeCCW)
                        Algo::Reverse(Ring);

                    std::vector<std::array<double, 2>> EarcutRing;
                    EarcutRing.reserve(Ring.Num());
                    for (const FVector2D& Point : Ring)
                    {
                        EarcutRing.push_back({Point.X, Point.Y});
                        Footprint.Add(Point);
                    }
                    EarcutPolygon.push_back(MoveTemp(EarcutRing));
                    MeshRings.Add(MoveTemp(Ring));
                }
                if (!bValidExterior || MeshRings.Num() == 0 || EarcutPolygon.empty()) continue;

                const std::vector<uint32_t> EarcutIndices = mapbox::earcut<uint32_t>(EarcutPolygon);
                bool bIndicesValid = !EarcutIndices.empty() && EarcutIndices.size() % 3 == 0;
                for (const uint32_t Index : EarcutIndices)
                    bIndicesValid = bIndicesValid && Index < static_cast<uint32_t>(Footprint.Num());
                if (!bIndicesValid)
                {
                    UE_LOG(LogTemp, Warning, TEXT("Skipping an OSM building: Earcut could not triangulate its rings."));
                    continue;
                }
                TArray<int32> RoofTriangles;
                RoofTriangles.Reserve(static_cast<int32>(EarcutIndices.size()));
                for (const uint32_t Index : EarcutIndices)
                    RoofTriangles.Add(static_cast<int32>(Index));

                FVector2D Min2D(BIG_NUMBER, BIG_NUMBER);
                FVector2D Max2D(-BIG_NUMBER, -BIG_NUMBER);
                for (const FVector2D& Point : MeshRings[0])
                {
                    Min2D.X = FMath::Min(Min2D.X, Point.X);
                    Min2D.Y = FMath::Min(Min2D.Y, Point.Y);
                    Max2D.X = FMath::Max(Max2D.X, Point.X);
                    Max2D.Y = FMath::Max(Max2D.Y, Point.Y);
                }
                const FVector2D Size2D = Max2D - Min2D;
                if (Size2D.X < 150.0 || Size2D.Y < 150.0 ||
                    Size2D.X > 50000.0 || Size2D.Y > 50000.0) continue;

                UProceduralMeshComponent* BuildingMesh =
                    NewObject<UProceduralMeshComponent>(this, TEXT("OSMBuildingFootprint"));
                BuildingMesh->SetupAttachment(SceneRoot);
                BuildingMesh->RegisterComponent();

                TArray<FVector> Vertices;
                TArray<int32> Triangles;
                TArray<FVector> Normals;
                TArray<FVector2D> UVs;
                TArray<FLinearColor> Colors;
                TArray<FProcMeshTangent> Tangents;

                const float FloorHeight = 320.0f;
                const int32 FloorCount = FMath::Clamp(FMath::FloorToInt(Height / FloorHeight), 1, 80);
                auto AddFloorSurface = [&](float Z, bool bFlip)
                {
                    const int32 Base = Vertices.Num();
                    for (const FVector2D& Point : Footprint)
                    {
                        Vertices.Add(FVector(Point.X, Point.Y, Z));
                        Normals.Add(bFlip ? -FVector::UpVector : FVector::UpVector);
                        UVs.Add(FVector2D(Point.X / 500.0, Point.Y / 500.0));
                    }
                    for (int32 I = 0; I < RoofTriangles.Num(); I += 3)
                    {
                        Triangles.Add(Base + RoofTriangles[I]);
                        Triangles.Add(Base + RoofTriangles[I + (bFlip ? 2 : 1)]);
                        Triangles.Add(Base + RoofTriangles[I + (bFlip ? 1 : 2)]);
                    }
                };

                // Hole-aware triangulation leaves real open courtyards through every slab.
                for (int32 Floor = 0; Floor < FloorCount; ++Floor)
                    AddFloorSurface(Floor * FloorHeight, false);
                AddFloorSurface(Height, false);

                auto AddFacadeQuad = [&](const FVector2D& A, const FVector2D& B,
                                          float BottomZ, float TopZ)
                {
                    if (TopZ <= BottomZ + 1.0f) return;
                    const FVector2D EdgeVector = B - A;
                    const FVector2D Edge = EdgeVector.GetSafeNormal();
                    const FVector WallNormal(Edge.Y, -Edge.X, 0.0f);
                    const int32 Base = Vertices.Num();
                    Vertices.Add(FVector(A.X, A.Y, BottomZ));
                    Vertices.Add(FVector(B.X, B.Y, BottomZ));
                    Vertices.Add(FVector(B.X, B.Y, TopZ));
                    Vertices.Add(FVector(A.X, A.Y, TopZ));
                    for (int32 V = 0; V < 4; ++V) Normals.Add(WallNormal);
                    const float EdgeUV = EdgeVector.Size() / 300.0f;
                    UVs.Add(FVector2D(0, BottomZ / 300.0f));
                    UVs.Add(FVector2D(EdgeUV, BottomZ / 300.0f));
                    UVs.Add(FVector2D(EdgeUV, TopZ / 300.0f));
                    UVs.Add(FVector2D(0, TopZ / 300.0f));
                    Triangles.Add(Base); Triangles.Add(Base + 1); Triangles.Add(Base + 2);
                    Triangles.Add(Base); Triangles.Add(Base + 2); Triangles.Add(Base + 3);
                };

                // A mapped doorway is only cut in the exterior ring. Inner rings become
                // courtyard-facing walls, not extra entrances.
                int32 DoorEdgeIndex = INDEX_NONE;
                float DoorCenterT = 0.5f;
                double BestEntranceDistanceSq = FMath::Square(450.0);
                for (const FVector& Entrance : EntrancePoints)
                {
                    const FVector2D E(Entrance.X, Entrance.Y);
                    for (int32 EdgeIndex = 0; EdgeIndex < MeshRings[0].Num(); ++EdgeIndex)
                    {
                        const FVector2D& A = MeshRings[0][EdgeIndex];
                        const FVector2D& B = MeshRings[0][(EdgeIndex + 1) % MeshRings[0].Num()];
                        const FVector2D AB = B - A;
                        const double LengthSq = AB.SizeSquared();
                        if (LengthSq < 1.0) continue;
                        const float T = FMath::Clamp(
                            static_cast<float>(FVector2D::DotProduct(E - A, AB) / LengthSq), 0.0f, 1.0f);
                        const FVector2D Closest = A + AB * T;
                        const double DistanceSq = FVector2D::DistSquared(E, Closest);
                        if (DistanceSq < BestEntranceDistanceSq)
                        {
                            BestEntranceDistanceSq = DistanceSq;
                            DoorEdgeIndex = EdgeIndex;
                            DoorCenterT = T;
                        }
                    }
                }

                for (int32 RingIndex = 0; RingIndex < MeshRings.Num(); ++RingIndex)
                {
                    const TArray<FVector2D>& Ring = MeshRings[RingIndex];
                    for (int32 I = 0; I < Ring.Num(); ++I)
                    {
                        const FVector2D& A = Ring[I];
                        const FVector2D& B = Ring[(I + 1) % Ring.Num()];
                        const float EdgeLength = static_cast<float>((B - A).Size());
                        if (RingIndex == 0 && I == DoorEdgeIndex &&
                            EdgeLength > 220.0f && Height > 220.0f)
                        {
                            const float HalfDoor = FMath::Min(90.0f, EdgeLength * 0.20f);
                            const float HalfT = HalfDoor / EdgeLength;
                            const float StartT = FMath::Clamp(DoorCenterT - HalfT, 0.0f, 1.0f);
                            const float EndT = FMath::Clamp(DoorCenterT + HalfT, 0.0f, 1.0f);
                            const FVector2D DoorA = FMath::Lerp(A, B, StartT);
                            const FVector2D DoorB = FMath::Lerp(A, B, EndT);
                            AddFacadeQuad(A, DoorA, 0.0f, Height);
                            AddFacadeQuad(DoorB, B, 0.0f, Height);
                            AddFacadeQuad(DoorA, DoorB, 220.0f, Height);
                        }
                        else
                        {
                            AddFacadeQuad(A, B, 0.0f, Height);
                        }
                    }
                }

                BuildingMesh->CreateMeshSection_LinearColor(
                    0, Vertices, Triangles, Normals, UVs, Colors, Tangents, true);
                BuildingMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
                BuildingMesh->SetCollisionProfileName(TEXT("BlockAll"));
                BuildingMesh->SetMobility(EComponentMobility::Static);
                ++BuildingCount;
            }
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
