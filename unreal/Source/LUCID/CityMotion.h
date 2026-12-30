#pragma once
#include "CoreMinimal.h"
#include "Traffic.h"

class ASurveyWalker;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USpotLightComponent;
class UAudioComponent;
class UInstancedStaticMeshComponent;

// Components are owned by the walker or by existing actors in the same level.
class FCityMotion
{
    friend class ASurveyWalker;
    struct Visual
    {
        UStaticMeshComponent* Body=nullptr;
        UMaterialInstanceDynamic* Paint=nullptr;
        double Yaw=0, Radius=0;
        float Lights=1,Steer=0,WheelDt=.25f;
        bool Braking=false,Close=true;
        int Indicator=0;
    };
    struct NearEffects
    {
        int Car=-1;
        USpotLightComponent* Front[2]{};
        USpotLightComponent* Rear=nullptr;
        UAudioComponent* Tires=nullptr;
    };
    Street::Flow Flow;
    TArray<Street::Person> Crossers;
    Visual Cars[Street::Count];
    NearEffects Effects[6];
    TArray<UStaticMeshComponent*> Coaches;
    UAudioComponent* Train=nullptr;
    TArray<FTransform> Splashes;
    UMaterialInstanceDynamic* Signals=nullptr;
    TArray<UPointLightComponent*> Lights[2];
    int LastPhase=-1;
    struct ParkedFinish
    {
        UStaticMeshComponent* Body;
        UMaterialInstanceDynamic* Paint;
        float Lamps,Axle;
        int Model;
        FVector Position,Forward;
        bool Relocated=false;
        double Wheel=0;
        bool Close=true;
        double Stopped=0.;
    };
    NearEffects Driver;
    UAudioComponent* EngineVoice=nullptr;
    class USoundWaveProcedural* Exhaust=nullptr;
    double EnginePhase=0,EngineHz=28,EngineNoise=0;
    FRandomStream NoiseStream{732};
    void DriverEffects(int Index,double Speed,bool Brake,bool Boost);
    bool CurbBlocked(FVector P,double Bottom,double Top) const;
    TArray<ParkedFinish> AtCurb;
    float Running=1,LastWet=-1,LastDay=-1,LastRun=-1;
    ASurveyWalker* Walker;
    void UpdateSignals();
    void CloseUp(FVector Eye,float Rain);
public:
    explicit FCityMotion(ASurveyWalker* Owner);
    void Tick(float Dt,float Rain);
    const Street::Car& ReviewCar(int Model) const;
    void Schedule(const FCityClock& Clock,float Glow,float Cover);
    const Street::Car& Service(int Area,int Kind) const
    {
        return Flow.Cars[Kind*Roads::HubCount+Area];
    }
    // Positions are copied for all simulation substeps, then cleared.
    bool CanEnter(int Box) const { return Flow.CanEnter(Box); }
    void AddCrosser(FVector P,int Box=-1) {Crossers.Add({P.X,P.Y,Box});}
    void HoldBus(int Stop)
    {
        auto& Bus=Flow.Cars[Stop%Roads::HubCount];
        if(Bus.WaitingAt(Stop)) Bus.Dwell=FMath::Max(Bus.Dwell,.65);
    }
    bool Blocked(FVector P,double Clearance=0.) const {return Flow.Blocked(P.X,P.Y,Clearance);}
};
