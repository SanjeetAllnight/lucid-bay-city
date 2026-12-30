#include "FrontEnd.h"
#include "Survey.h"
#include "CityLife.h"
#include "CityMotion.h"
#include "Districts.h"
#include "Pedestrians.h"
#include "PlayerFiles.h"
#include "Camera/CameraTypes.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

void ASurveyWalker::SetPointer(APlayerController* PC)
{
    if(IsBlockingModal()) HideUI=false;
    const bool WantsPointer=Front.Open() || CityMap || Garage || Shops.Active() || IsBlockingModal();
    if(WantsPointer==MenuPointer) return;
    MenuPointer=WantsPointer;
    PC->SetShowMouseCursor(WantsPointer);
    if(MenuPointer)
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
            .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else
    {
        PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        MouseWarmup=2;
    }
}

void ASurveyWalker::OpenFront(ECityPage Page)
{
    if(!Front.Open())
    {
        SaveProgress(0.f,true);
        Front.Main=0;
        Front.Track=Districts::Zone(GetActorLocation());
        Front.Line=Front.Track;
    }
    if(Page==ECityPage::Pass) Front.PassFrom=Front.Page;
    Front.Page=Page;
    Front.MessageTime=0;
    Front.Answer=0;
    ApplyAudio();
}

void ASurveyWalker::LeaveFront(bool ResumeSpot)
{
    using Log=CityBook::Log;
    const bool Starting=Front.Title;
    Front.Title=false;
    Front.Page=ECityPage::Off;
    Front.MessageTime=0;
    Front.WasFocused=FApp::HasFocus();
    MouseWarmup=3;
    if(Starting)
    {
        auto& B=Front.Book;
        SandboxActive=true;
        Life->Clock.Hour=double(B[Log::Minute])/60.;
        WeatherMode=B[Log::Weather];
        WeatherTimer=0;
        Front.Fade=Front.Steady()?0.f:.36f;
        if(ResumeSpot && B[Log::Played])
        {
            FVector Spot(B[Log::X],B[Log::Y],0.);
            Spot.Z=ActiveGround(Spot);
            if(!Blocked(Spot))
            {
                FootYaw=B[Log::Facing];
                SetActorLocation(Spot);
                if(Controller) Controller->SetControlRotation(FRotator(-5.,FootYaw,0.));
                ChooseRoute(Districts::Zone(Spot));
            }
            else
            {
                VisitDistrict(Districts::Zone(Spot));
                SetStatusHint(TEXT("Your last spot was occupied. You’re at the nearest district stop."),4.f);
            }
        }
        else if(ResumeSpot)
        {
            SetStatusHint(TEXT("WASD to walk   ·   Mouse to look   ·   Esc for the city guide"),7.f);
        }
        UpdateAvatar(0);
    }
    ApplyAudio();
}

void ASurveyWalker::MainAction(int Index)
{
    Front.Main=Index;
    switch(Index)
    {
    case 0: LeaveFront();break;
    case 1: OpenFront(ECityPage::Guide);break;
    case 2: OpenFront(ECityPage::Controls);break;
    case 3: OpenFront(ECityPage::Options);break;
    case 4: OpenFront(ECityPage::Credits);break;
    case 5: OpenFront(ECityPage::Quit);break;
    }
}

bool ASurveyWalker::CanStartActivity() const
{
    return Front.Title || (Driven<0 && !Ride.Active() && !Seat.Active() && !WillowGame.Game.Active() &&
        !bDroneMode && JumpZ<=1 && !Photo.Active && !CityMap && !Garage && !Shops.Active() &&
        Modal==EModalState::None);
}

void ASurveyWalker::VisitDistrict(int K)
{
    if(K<0 || K>=CityBook::Areas || Driven>=0) return;
    ResetWalk();
    PinnedStop=-1;
    ReturnStop=false;
    ChooseRoute(K);
    CityMap=false;
    if(!K && !FreeRoam) return;
    const FVector Start=Districts::Stop(K);
    const FRotator Looks[]={{7,0,0},{9,143,0},{20,90,0},{2,77,0},{9,-90,0}};
    const TCHAR* Hints[]={
        TEXT("The metro is ahead. Palace Lane is behind you."),
        TEXT("Meridian Tower is north of Exchange Square."),
        TEXT("Bay Tool Works is north of Freight Yard 09."),
        TEXT("Either arch bridge will take you across the inlet."),
        TEXT("Cross the road to the south for the community gardens.")};
    for(double R:{0.,140.,290.,470.})
    for(int J=0;J<(R==0.?1:8);J++)
    {
        FVector Spot=Start+FRotator(0,J*45.,0).Vector()*R;
        Spot.Z=ActiveGround(Spot);
        if(Blocked(Spot)) continue;
        if(Controller) Controller->SetControlRotation(Looks[K]);
        FootYaw=Looks[K].Yaw;
        SetActorLocation(Spot);
        UpdateAvatar(0);
        SetStatusHint(Hints[K],5.f);
        return;
    }
    SetStatusHint(TEXT("The stop is blocked. You’re back on Canal Avenue."));
}

void ASurveyWalker::StartActivity()
{
    if(!CanStartActivity())
    {
        Front.Tell(TEXT("Return to the street on foot to travel."));
        return;
    }
    LeaveFront();
    HideUI=false;
    PinnedStop=-1;
    Shops.Guide=-1;
    FreeRoam=true;
    UpdateAvatar(0);
    bool OK=true;
    switch(Front.Activity)
    {
    case CityBook::Prints:
    {
        int Which=Chroma::Lab;
        for(int I=0;I<Chroma::Count;I++)
        {
            int Face=(Chroma::Lab+I)%Chroma::Count;
            if(Photo.Prints[Face].IsEmpty()) {Which=Face;break;}
        }
        OK=VisitShop(Which);
        break;
    }
    case CityBook::Parcels:
        if(Shops.Book.Parcel>=0)
        {
            SetStatusHint(TEXT("Follow the gold arrow. Press E at the door to hand over the parcel."),6.f);
            break;
        }
        for(int I=0;I<Local::Count;I++)
            if(Shops.Ready[I] && !Shops.Book.Delivered(I) && ShopOpen(I)) {Shops.Selected=I;break;}
        CityMap=Shops.Directory=true;
        break;
    case CityBook::Lines:
    {
        int Id=Front.Line%Roads::HubCount,Kind=Front.Line/Roads::HubCount;
        RouteKind=Kind;ReturnStop=false;
        ChooseRoute(Id);
        OK=VisitPlatform(Id,Kind);
        if(OK) SetStatusHint(TEXT("Press E to board. Space speeds up the wait and the ride."),5.f);
        break;
    }
    case CityBook::Goals:
        OK=WillowGame.Visit(*this);
        if(OK) WillowGame.Enter(*this);
        break;
    case CityBook::Tracks:
        VisitDistrict(Front.Track);
        OK=Districts::Zone(GetActorLocation())==Front.Track;
        if(OK)
        {
            OpenGarage();
            Front.LaunchRace=Garage;
        }
        break;
    case CityBook::Dispatch:
        FreeRoam=false;
        ResetWalk();
        bRequireERelease=true;
        if(Mission.CanOpenReport()) Modal=EModalState::Dispatch;
        else SetStatusHint(TEXT("Follow the gold marker. Tab opens your field notes. J returns to free roam."),6.f);
        break;
    case CityBook::Edition:
        OK=VisitGallery();
        if(OK)
        {
            if(!Showing()) Life->Clock.Hour=18.5;
            SetStatusHint(Photo.Collected()==4?TEXT("Press E at a print to collect your Night Edition."):
                TEXT("Press E at an empty frame to visit that photo location."),5.f);
        }
        break;
    }
    if(!OK) SetStatusHint(TEXT("That spot is busy. Try again in a moment."),4.f);
    MouseWarmup=3;
}

bool ASurveyWalker::FrontCamera(FMinimalViewInfo& Out) const
{
    if(!Front.Open()) return false;
    if(!Front.Title)
    {
        if(!Front.HasView) return false;
        Out.Location=Front.Eye;
        Out.Rotation=Front.Lens;
        Out.FOV=Front.Fov;
        return true;
    }
    // Low, slow dolly down Canal Avenue. Keep the vanishing point clear
    // of the menu, with the illuminated shop fronts beside the tram line.
    const double Phase=Front.Steady()?0.:Front.Age*.092;
    Out.Location=FVector(-5490.+385.*sin(Phase),-442.+88.*sin(.79*Phase),341.+29.*cos(Phase));
    Out.Rotation=FRotator(3.4+.8*sin(Phase),-8.7+1.7*cos(Phase),0);
    Out.FOV=65.;
    return true;
}

bool ASurveyWalker::HandleFront(float Dt,APlayerController* PC)
{
    using Page=ECityPage;
    using Pref=CityBook::Options;
    auto Press=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto& F=Front;
    CheckPass();
    if(!F.Open())
    {
        F.Fade=FMath::Max(0.f,F.Fade-Dt);
        if(F.AwardTime>0 && !HideUI && !Photo.Active && !WillowGame.Game.Active() && !Ride.Active() &&
            !CityMap && !Garage && !Shops.Active() && Modal==EModalState::None)
            F.AwardTime=FMath::Max(0.f,F.AwardTime-Dt);
        const bool Focused=FApp::HasFocus();
        const bool LostFocus=F.WasFocused && !Focused;
        const bool Escape=Press(EKeys::Escape) && !Ride.Active() && !WillowGame.Game.Active() &&
            !Garage && !CityMap && !Photo.Active && !Shops.Active() && Modal==EModalState::None;
        // Wait for the photo write to finish without losing a pending
        // focus change. Otherwise a race can run on behind another app.
        if(!Photo.PendingFile.IsEmpty()) return false;
        F.WasFocused=Focused;
        if(!Escape && !Press(EKeys::F10) && !LostFocus) return false;
        OpenFront(Page::Main);
        return true;
    }
    if(F.Title)
    {
        Dt=FMath::Min(Dt,.1f);
        F.Age+=Dt;
        Weather(Dt);
        Life->Tick(Dt);
        UpdateHours();
        Pedestrians->Tick(Dt,Rain,GetActorLocation());
        Motion->Tick(Dt,Rain);
    }
    if(F.MessageTime>0) F.MessageTime-=Dt;
    if(!F.Postcard.IsEmpty()) return true;
    FMenuTarget Pick;
    if(MenuPointer && Press(EKeys::LeftMouseButton))
    {
        float X=0,Y=0;
        auto* HUD=Cast<ASurveyHUD>(PC->GetHUD());
        if(HUD && PC->GetMousePosition(X,Y)) Pick=HUD->Pick(X,Y);
    }
    using Choice=EMenuPick;
    auto Is=[&](Choice V){return Pick.Action==V;};
    bool Back=Press(EKeys::Escape) || Is(Choice::Close) || Press(EKeys::RightMouseButton);
    bool Accept=Press(EKeys::Enter) || Press(EKeys::SpaceBar) || Is(Choice::Accept);
    const int Move=int(Press(EKeys::Down)||Press(EKeys::S)||Press(EKeys::MouseScrollDown))-
                   int(Press(EKeys::Up)||Press(EKeys::W)||Press(EKeys::MouseScrollUp));
    const int Step=int(Press(EKeys::Right)||Press(EKeys::D)||Is(Choice::Next))-
                   int(Press(EKeys::Left)||Press(EKeys::A)||Is(Choice::Previous));
    if(Back || Accept || Move || Step || Press(EKeys::P) || Pick.Action!=Choice::None)
        PlayCue(EMissionCue::SwitchClick);
    auto Cycle=[](int& Value,int Shift,int Count){Value=(Value+Shift+Count)%Count;};
    if(Press(EKeys::F10) && !F.Title) {LeaveFront();return true;}
    if(F.Page==Page::Quit || F.Page==Page::Restart || F.Page==Page::ReturnParcel)
    {
        if(Move || Step) F.Answer=1-F.Answer;
        if(Is(Choice::Answer)) {F.Answer=Pick.Index;Accept=true;}
        if(!Back && !Accept) return true;
        if(Back || !F.Answer)
        {
            if(F.Page==Page::Quit) OpenFront(Page::Main);
            else LeaveFront();
        }
        else if(F.Page==Page::Quit)
        {
            SaveProgress(0.f,true);
            FPlatformMisc::RequestExit(false);
        }
        else if(F.Page==Page::Restart)
        {
            LeaveFront();
            ResetMission();
        }
        else
        {
            LeaveFront();
            Shops.Book.Parcel=-1;
            Shops.Save();
            Shops.Guide=-1;
            Shops.Directory=CityMap=false;
            SetStatusHint(TEXT("Delivery cancelled. The shop has the parcel again."));
        }
        return true;
    }
    if(F.Page==Page::Main)
    {
        Cycle(F.Main,Move,6);
        if(Back)
        {
            if(F.Title) OpenFront(Page::Quit);
            else LeaveFront();
        }
        else if(Is(Choice::Passport) || Press(EKeys::P)) OpenFront(Page::Pass);
        else if(Is(Choice::Main)) MainAction(Pick.Index);
        else if(Accept) MainAction(F.Main);
        return true;
    }
    if(Back || (F.Page==Page::Pass && Press(EKeys::P)))
    {
        OpenFront(F.Page==Page::Pass?F.PassFrom:Page::Main);
        return true;
    }
    if(F.Page==Page::Guide)
    {
        Cycle(F.Activity,Move,CityBook::Count);
        if(Is(Choice::Activity)) F.Activity=Pick.Index;
        if(F.Activity==CityBook::Lines) Cycle(F.Line,Step,2*Roads::HubCount);
        if(F.Activity==CityBook::Tracks) Cycle(F.Track,Step,CityBook::Areas);
        if(Is(Choice::Passport) || Press(EKeys::P)) OpenFront(Page::Pass);
        else if(Accept) StartActivity();
    }
    else if(F.Page==Page::Pass)
    {
        if(Accept || Is(Choice::Export)) SavePass();
    }
    else if(F.Page==Page::Controls)
    {
        Cycle(F.Topic,Step?Step:Move,5);
        if(Is(Choice::Topic)) F.Topic=Pick.Index;
    }
    else if(F.Page==Page::Options)
    {
        Cycle(F.Setting,Move,Pref::Number);
        if(Is(Choice::Previous) || Is(Choice::Next) || Is(Choice::Setting)) F.Setting=Pick.Index;
        const auto Before=F.Preferences;
        if(Is(Choice::Defaults) || Press(EKeys::R)) F.Preferences=Pref{};
        else if(Step || Accept || Is(Choice::Setting)) F.Preferences.Shift(F.Setting,Step?Step:1);
        if(F.Preferences.Values!=Before.Values)
        {
            if(F.Preferences[Pref::Volume]!=Before[Pref::Volume]) ApplyAudio();
            if(F.Preferences[Pref::Screen]!=Before[Pref::Screen] && !PlayerFiles::Review()) ApplyScreen();
            if(F.Preferences[Pref::Graphics]!=Before[Pref::Graphics] || F.Preferences[Pref::Limit]!=Before[Pref::Limit] ||
               F.Preferences[Pref::Sync]!=Before[Pref::Sync]) ApplyGraphics();
            SaveProgress(0.f,true);
        }
    }
    return true;
}
