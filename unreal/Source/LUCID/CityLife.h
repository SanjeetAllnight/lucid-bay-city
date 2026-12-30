#pragma once
#include "CoreMinimal.h"
#include "CityClock.h"
class ASurveyWalker;
class FCityLife
{
    ASurveyWalker* W;
    class UDirectionalLightComponent* Sun=nullptr,*Fill=nullptr;
    class USkyLightComponent* Sky=nullptr;
    class UProceduralMeshComponent *Detail=nullptr,*Stars=nullptr,*Moon=nullptr;
    struct Lamp { class UPointLightComponent* Light; float Power; bool Shop; };
    TArray<Lamp> Lamps;
    class UMaterialInstanceDynamic* SkyImage=nullptr,*StreetMaterial=nullptr;
    TMap<FString,UMaterialInstanceDynamic*> Finish;
    TSharedPtr<struct FStreetSound> Audio;
    double LightWait=0,MotionWait=0,T=0,Shift=0;
    void Lighting();
public:
    FCityClock Clock;
    float Exposure=0;
    explicit FCityLife(ASurveyWalker* In);
    UMaterialInstanceDynamic* StreetFinish() const { return StreetMaterial; }
    UMaterialInstanceDynamic* TrimFinish() const { return Finish.FindRef(TEXT("M_trim")); }
    void Tick(float Dt);
};
