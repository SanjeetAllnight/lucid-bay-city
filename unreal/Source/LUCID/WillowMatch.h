#pragma once
#include "CoreMinimal.h"
#include "WillowFive.h"

class ASurveyWalker;
class UProceduralMeshComponent;
class APlayerController;
struct FMinimalViewInfo;

// All pitch components are registered with, and owned by, the walker.
// Neither the released ball nor the net requires a ticking actor.
struct FWillowMatch
{
    Willow::Round Game;
    int Best[2]{};
    bool NewBest=false,CanSave=true,Saved=true,CloseView=false;
    FString File;
    UProceduralMeshComponent* Ball=nullptr;
    UProceduralMeshComponent* Net=nullptr;
    UProceduralMeshComponent* Shadow=nullptr;
    TArray<FVector> Rest,NetPoints;
    bool Ripple=false;
    int Contact=202;
    void Install(ASurveyWalker& W);
    bool Visit(ASurveyWalker& W);
    bool Near(const ASurveyWalker& W) const;
    void Enter(ASurveyWalker& W);
    void Leave(ASurveyWalker& W,bool Restore=true);
    void Tick(ASurveyWalker& W,float Dt,APlayerController* PC);
    void Camera(FMinimalViewInfo& Out,FIntPoint Window,bool Steady) const;
    static FVector World(Willow::Point P);
    static bool Evening(const ASurveyWalker& W);
private:
    void SaveBest();
    void Place(ASurveyWalker& W,float Dt);
    void UpdateBall();
    void MakeBall();
    void MakeNet();
};
