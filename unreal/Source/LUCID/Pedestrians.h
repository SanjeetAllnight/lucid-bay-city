#pragma once
#include "CoreMinimal.h"
#include "CityClock.h"

class ASurveyWalker;
class UProceduralMeshComponent;

// Shared local walking network. Only nearby residents consume a rendering slot.
class FPedestrians
{
    struct Person;
    struct Neighborhood;
    struct WardrobeCache;
    TSharedPtr<WardrobeCache> Patterns;
    TArray<TSharedPtr<Person>> Cast;
    TArray<TSharedPtr<Person>> Keepers;
    void UpdateShops(double Dt,FVector Eye);
    void Kick();
    TSharedPtr<Person> Hero;
    UProceduralMeshComponent* Ground=nullptr;
    TArray<FVector> ContactVertices;
    TArray<FColor> ContactWeights;
    void UpdateContacts();
    TSharedPtr<Neighborhood> Area;
    ASurveyWalker* Host=nullptr;
    int Crossings=0,Seated=0,Boarded=0,Alighted=0,Sheltered=0;
    void Populate(FVector Eye);
    void Move(Person& P,double Dt,float Rain,FVector Eye);
public:
    explicit FPedestrians(ASurveyWalker* Walker);
    FCityClock Clock;
    bool Scheduled=false;
    void Schedule(const FCityClock& In,float Rain) { Clock=In;Scheduled=true; }
    void Report() const;
    int GalleryViewers() const;
    int PitchSpectators(bool Cheering=false) const;
    static double EyeHeight(int LookId);
    void Avatar(bool Show,FVector P,double Yaw,double Distance,bool Airborne,float Dt);
    void Board(const struct FSeatMotion& Seat,float Dt);
    bool InPath(FVector P,FVector Forward,double Length,double Width) const;
    void Tick(float Dt,float Rain,FVector Eye);
};
