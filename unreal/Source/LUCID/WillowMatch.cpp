#include "WillowMatch.h"
#include "Survey.h"
#include "PlayerFiles.h"
#include "CityLife.h"
#include "CourtKit.h"
#include "Pedestrians.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraTypes.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include "WillowBall.inl"

FVector FWillowMatch::World(Willow::Point P)
{
    FVector V=Court::School()+FVector(Willow::PitchNorth+P.U,Willow::GoalEast+P.D,0.);
    V.Z=V.X*.00055+V.Y*.002+Willow::Surface+P.H;
    return V;
}

void FWillowMatch::Install(ASurveyWalker& W)
{
    auto* Leather=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BayCity_04/Materials/M_prop.M_prop"));
    auto* Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pedestrians/M_Contact.M_Contact"));
    if(!Leather || !Ground) {UE_LOG(LogTemp,Warning,TEXT("Willow pitch is missing a material"));return;}
    auto Component=[&](UMaterialInterface* Material,float Distance)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(&W);
        Mesh->SetAbsolute(true,true,true);
        Mesh->SetWorldLocation(World({}));
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->SetCullDistance(Distance);
        Mesh->SetMaterial(0,Material);
        Mesh->RegisterComponent();
        return Mesh;
    };
    Ball=Component(Leather,5200);
    Shadow=Component(Ground,4800);
    Net=Component(Leather,7200);
    MakeBall();
    MakeNet();
    UpdateBall();
    File=PlayerFiles::Path(TEXT("willow-five.txt"));
    bool Found=false;
    CanSave=PlayerFiles::ReadNumbers(TEXT("willow-five.txt"),TEXT("WILLOW 1"),Best,2,Found);
    for(int Score:Best) if(Score<0 || Score>15) CanSave=false;
    if(!CanSave) {Best[0]=Best[1]=0;Saved=false;}
}

void FWillowMatch::SaveBest()
{
    int& Top=Best[int(Game.Lights)];
    NewBest=Game.Score>Top;
    if(!CanSave || (!NewBest && Saved)) return;
    Top=FMath::Max(Top,Game.Score);
    Saved=PlayerFiles::SaveNumbers(TEXT("willow-five.txt"),TEXT("WILLOW 1"),Best,2);
    if(!Saved) UE_LOG(LogTemp,Warning,TEXT("Could not save Willow Five scores in %s"),*File);
}

bool FWillowMatch::Evening(const ASurveyWalker& W)
{
    return W.Life && Willow::UnderLights(W.Life->Clock.Hour);
}

bool FWillowMatch::Visit(ASurveyWalker& W)
{
    if(!Ball || W.Driven>=0 || !W.FreeRoam) return false;
    auto P=World({-62.,Willow::Spots[0].D+146.,0.});
    if(W.Blocked(P)) return false;
    W.ResetWalk();
    W.CityMap=W.HideUI=false;
    W.PinnedStop=-1;
    W.SetActorLocation(P);
    W.FootYaw=-87.;
    W.Controller->SetControlRotation(FRotator(-10.,W.FootYaw,0));
    W.MouseWarmup=2;
    W.UpdateAvatar(0);
    W.SetStatusHint(Evening(W)?TEXT("Floodlights   ·   Five moving targets until 22:00"):
        TEXT("Willow Five   ·   Moving targets from 17:00 to 22:00"),4.f);
    return true;
}

bool FWillowMatch::Near(const ASurveyWalker& W) const
{
    if(!Ball || !W.FreeRoam || W.Driven>=0 || W.JumpZ>1. || W.bDroneMode || W.Photo.Active ||
       W.Ride.Active() || W.Seat.Active()) return false;
    return FVector::DistSquared2D(W.GetActorLocation(),World(Willow::Spots[0]))<FMath::Square(290.);
}

void FWillowMatch::Enter(ASurveyWalker& W)
{
    Game.Begin(Evening(W));
    CloseView=NewBest=false;
    W.PivotTurn={};
    W.HideUI=W.bScanning=false;
    W.JumpZ=W.JumpSpeed=W.CameraDistance=W.StatusHintTimer=0;
    W.VelocityXY=FVector::ZeroVector;
    W.MouseWarmup=2;
    Place(W,0.f);
}

void FWillowMatch::Leave(ASurveyWalker& W,bool Restore)
{
    if(!Game.Active()) return;
    Game={};
    UpdateBall();
    if(!Restore) return;
    W.MouseWarmup=2;
    W.HideUI=false;
    W.CameraDistance=0.;
    W.Controller->SetControlRotation(FRotator(-7.,W.FootYaw,0));
    W.UpdateAvatar(0);
}

void FWillowMatch::Place(ASurveyWalker& W,float Dt)
{
    const auto Origin=Willow::Spots[Game.Index];
    const FVector Launch=World(Origin);
    const auto Dir=FVector(Game.Aim.U-Origin.U,-Origin.D,0.).GetSafeNormal();
    const auto Side=FVector(-Dir.Y,Dir.X,0);
    FVector Root=Launch-Dir*34.-Side*10.;
    Root.Z=W.ActiveGround(Root)+1.8;
    W.SetActorLocation(Root);
    W.FootYaw=Dir.Rotation().Yaw;
    W.Controller->SetControlRotation(FRotator(0.,W.FootYaw,0.));
    if(W.Pedestrians) W.Pedestrians->Avatar(true,Root,W.FootYaw,0.,false,Dt);
    UpdateBall();
}

void FWillowMatch::Tick(ASurveyWalker& W,float Dt,APlayerController* PC)
{
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Held=[&](FKey K){return PC->IsInputKeyDown(K);};
    if(Press(EKeys::Escape) || Press(EKeys::E) || Press(EKeys::M))
    {
        Leave(W);
        if(Press(EKeys::M)) {W.ChooseRoute(4);W.CityMap=true;}
        return;
    }
    if(Press(EKeys::Home)) { W.ResetWalk();W.HideUI=false;return; }
    if(Press(EKeys::R) || (Game.Phase==Willow::Stage::End && Press(EKeys::Enter))) { Enter(W); return; }
    if(Press(EKeys::H)) W.HideUI=!W.HideUI;
    if(Press(EKeys::V)) CloseView=!CloseView;
    if(Game.Ready() && !(Game.Phase==Willow::Stage::Aim && Held(EKeys::Tab)))
    {
        float X=0,Y=0;
        W.ReadLook(PC,X,Y);
        const double Rate=(Held(EKeys::LeftShift)?58.:171.)*Dt;
        int Side=(Held(EKeys::Right)||Held(EKeys::D))-(Held(EKeys::Left)||Held(EKeys::A));
        int Lift=(Held(EKeys::Up)||Held(EKeys::W))-(Held(EKeys::Down)||Held(EKeys::S));
        Game.Adjust(.64*X+Rate*Side,-.64*Y+Rate*Lift);
        if(Press(EKeys::MiddleMouseButton)) Game.Aim={0.,86.};
        if(Press(EKeys::LeftMouseButton) || Press(EKeys::SpaceBar)) Game.Charge();
        if(!Held(EKeys::LeftMouseButton) && !Held(EKeys::SpaceBar)) Game.Strike(W.Rain);
    }
    if(Game.Phase==Willow::Stage::End) return;
    int Cues=Game.Advance(Dt);
    if(Cues&Willow::Boot) W.PlayCue(EMissionCue::Kick);
    else if(Cues&Willow::Woodwork) W.PlayCue(EMissionCue::Post);
    else if(Cues&Willow::Ribbon) W.PlayCue(EMissionCue::Net);
    else if(Cues&Willow::Bounce) W.PlayCue(EMissionCue::Bounce);
    if(Game.Phase==Willow::Stage::End)
    {
        SaveBest();
        if(Game.Goals) W.Stamp(CityBook::Goals);
        W.HideUI=false;
    }
    Place(W,Dt);
}

void FWillowMatch::Camera(FMinimalViewInfo& Out,FIntPoint Window,bool Steady) const
{
    const auto Spot=Willow::Spots[Game.Index];
    const bool Flight=Game.Phase==Willow::Stage::Flight || Game.Phase==Willow::Stage::End;
    const double Zoom=Flight && !Steady?FMath::SmoothStep(.035,.57,Game.Shot.Age):0.;
    // Stay on the same shoulder relative to the goal from all five
    // starting positions. Fit the boots and backstop even on a wide screen.
    const FVector Line=FVector(-Spot.U,-Spot.D,0.).GetSafeNormal();
    const FVector Right(-Line.Y,Line.X,0.);
    const FVector Eye=World({Spot.U,Spot.D,CloseView?99.:127.})+
        (CloseView?Line*102.:Right*109.-Line*366.);
    Out.Location=Eye;
    Out.Rotation=(World({0.,0.,84.})-Eye).Rotation();
    if(!CloseView) Out.Rotation.Pitch=FMath::Lerp(-6.6,Out.Rotation.Pitch,Zoom);
    const double Distance=FVector::Dist2D(Eye,World({}));
    const double Wide=Window.Y>0?FMath::Max(1.,(double(Window.X)/Window.Y)*9./16.):1.;
    const double Half=CloseView?262./Distance:FMath::Lerp(.634,366./Distance,Zoom);
    Out.FOV=FMath::RadiansToDegrees(2.*atan(Half*Wide));
}
