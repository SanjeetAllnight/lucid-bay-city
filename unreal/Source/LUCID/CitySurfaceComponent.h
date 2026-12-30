#pragma once
#include "CoreMinimal.h"
#include "Components/MeshComponent.h"
#include "CitySurfaceComponent.generated.h"

namespace Districts { struct Batch; }
struct FCitySurfaceData;
using FCitySurfacePtr=TSharedPtr<const FCitySurfaceData,ESPMode::ThreadSafe>;

// Immutable visual geometry only. The city grid, walkable grade, traffic
// and shelter logic are always evaluated in full precision.
UCLASS(Transient)
class UCitySurfaceComponent final : public UMeshComponent
{
    GENERATED_BODY()
public:
    // Empty source sections are skipped, material slots are contiguous.
    static FCitySurfacePtr Prepare(const Districts::Batch* Parts,int32 Count);
    void Install(FCitySurfacePtr Surface);
    virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
    virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;
    virtual int32 GetNumMaterials() const override;
    virtual void GetResourceSizeEx(FResourceSizeEx& CumulativeResourceSize) override;
    static void Report(AActor* Owner);
private:
    FCitySurfacePtr Data;
};
