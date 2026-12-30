#include "ShopRounds.h"
#include "Survey.h"
#include "PlayerFiles.h"
#include "CityLife.h"
#include "CityMotion.h"
#include "Districts.h"
#include "Pedestrians.h"
#include "Camera/CameraTypes.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"

namespace
{
int Lookup(int Key)
{
    for(int I=0;I<Local::Count;++I) if(Local::Doors[I].Key()==Key) return I;
    return -1;
}
}

void FShopRounds::Load()
{
    if(File.IsEmpty()) File=PlayerFiles::Path(TEXT("rounds.txt"));
    if(!IFileManager::Get().FileExists(*File)) return;
    TArray<FString> Lines;
    if(IFileManager::Get().FileSize(*File)>8192 || !FFileHelper::LoadFileToStringArray(Lines,*File) || Lines.IsEmpty() || Lines[0]!=TEXT("BAY-CITY 1"))
    {
        Writable=false;
        SaveFailed=true;
        return;
    }
    Local::Log Read;
    for(int I=1;I<Lines.Num();++I)
    {
        FString Action,Number;
        int32 Value=-1;
        if(!Lines[I].Split(TEXT(" "),&Action,&Number) || !LexTryParseString(Value,*Number) || Number!=FString::FromInt(Value))
        {Writable=false;break;}
        if(Action==TEXT("stop") && Value>=0 && Value<Roads::StopCount)
        {
            Read.Discover(Value);
            continue;
        }
        int Id=Lookup(Value);
        if(Id<0) {Writable=false;break;}
        if(Action==TEXT("met")) Read.Visit(Id);
        else if(Action==TEXT("sent")) Read.Done|=1u<<Id;
        else if(Action==TEXT("parcel") && Read.Parcel<0) Read.Parcel=Id;
        else {Writable=false;break;}
    }
    if(Writable) Book=Read;
    else SaveFailed=true;
}

void FShopRounds::Save()
{
    if(File.IsEmpty() || !Writable) return;
    FString Data=TEXT("BAY-CITY 1\n");
    for(int I=0;I<Local::Count;++I)
    {
        const int Key=Local::Doors[I].Key();
        if(Book.Known(I)) Data+=FString::Printf(TEXT("met %d\n"),Key);
        if(Book.Delivered(I)) Data+=FString::Printf(TEXT("sent %d\n"),Key);
        if(Book.Parcel==I) Data+=FString::Printf(TEXT("parcel %d\n"),Key);
    }
    for(int I=0;I<Roads::StopCount;++I)
        if(Book.Platforms&(1u<<I)) Data+=FString::Printf(TEXT("stop %d\n"),I);
    SaveFailed=!PlayerFiles::Write(File,Data);
    if(SaveFailed) UE_LOG(LogTemp,Warning,TEXT("Could not save shop rounds in %s"),*File);
}

void FShopRounds::Discover(int Stop)
{
    if(Book.Discover(Stop)) Save();
}

void ASurveyWalker::SetUpShops()
{
    Shops.Load();
    for(int Id=0;Id<Local::Count;++Id)
    {
        auto Floor=[&](double Distance,double Along){
            FVector Q=Local::Frontage(Id,Distance,Along);
            Q.Z=ActiveGround(Q);
            return Q;
        };
        // Leave space for an approach along the walk, under the canopy.
        for(double Side:{1.,-1.})
        {
            FVector Stall=Floor(2786.,Side*117.);
            FVector Spot=Floor(2940.,-Side*39.);
            if(StaticBlocked(Stall) || StaticBlocked(Spot) || !Sheltered(Stall+FVector(0,0,156))) continue;
            bool Clear=true;
            for(int J=0;J<10;++J)
                if(StaticBlocked(FMath::Lerp(Spot,Stall,J*.1))) { Clear=false;break; }
            if(!Clear) continue;
            Shops.Approach[Id]=Spot;
            Shops.Clerk[Id]=Stall;
            Shops.Ready[Id]=true;
            break;
        }
        if(!Shops.Ready[Id])
        {
            UE_LOG(LogTemp,Warning,TEXT("LUCID counter blocked %s %d"),Local::Stores[Id].Shop,Local::Doors[Id].Number());
            continue;
        }
        const auto& Door=Local::Doors[Id];
        const double Leaf=StreetPattern::WallLength*.5+4.-StreetPattern::DoorInset(Door.I,Door.J,Door.Face);
        auto* Sign=NewObject<UTextRenderComponent>(this);
        Sign->SetAbsolute(true,true,true);
        FVector Origin=Local::Frontage(Id,Leaf+9.4,52.);
        Origin.Z=144.5+Origin.X*.00055+Origin.Y*.002;
        Sign->SetWorldLocationAndRotation(Origin,Local::Normal(Id).Rotation());
        Sign->SetWorldSize(11.5);
        Sign->SetHorizontalAlignment(EHTA_Center);
        Sign->SetVerticalAlignment(EVRTA_TextCenter);
        Sign->SetCullDistance(3000);
        Sign->SetCastShadow(false);
        Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Sign->RegisterComponent();
        Shops.Hours[Id]=Sign;
    }
    UpdateHours();
}

void ASurveyWalker::UpdateHours()
{
    if(!Life || int(Life->Clock.Hour)==Shops.ShownHour) return;
    Shops.ShownHour=int(Life->Clock.Hour);
    for(int Id=0;Id<Local::Count;++Id) if(auto* Sign=Shops.Hours[Id])
    {
        const bool Open=ShopOpen(Id);
        Sign->SetText(FText::FromString(Open?TEXT("OPEN"):TEXT("CLOSED")));
        Sign->SetTextRenderColor(Open?FColor(158,250,210):FColor(254,184,104));
    }
}

int ASurveyWalker::ShopNear() const
{
    if(!FreeRoam || bDroneMode || JumpZ>1 || Driven>=0 || Ride.Active() || Seat.Active() || Photo.Active)
        return -1;
    const FVector P=GetActorLocation();
    for(int I=0;I<Local::Count;++I)
    {
        if(!Shops.Ready[I] || FVector::DistSquared2D(P,Shops.Clerk[I])>FMath::Square(369.)) continue;
        const FVector D=P-Local::Frontage(I,2685.);
        if((D|Local::Normal(I))<0 || (D|Local::Normal(I))>425.) continue;
        if(FMath::Abs(D|Local::Tangent(I))>273.) continue;
        bool Clear=true;
        for(int StepIndex=1;StepIndex<7;++StepIndex)
            if(StaticBlocked(FMath::Lerp(P,Shops.Clerk[I],StepIndex/7.))) {Clear=false;break;}
        if(Clear) return I;
    }
    return -1;
}

bool ASurveyWalker::MeetShop(int Id)
{
    if(!Local::Valid(Id) || !Shops.Ready[Id]) return false;
    for(double Shift:{0.,-75.,75.,-140.,140.})
    {
        FVector P=Shops.Approach[Id]+Local::Tangent(Id)*Shift;
        P.Z=ActiveGround(P);
        if(Blocked(P) || (Pedestrians && Pedestrians->InPath(P,Local::Normal(Id),23.,23.)) ||
           FVector::DistSquared2D(P,Shops.Clerk[Id])>FMath::Square(317.)) continue;
        ResetWalk();
        CityMap=false;
        HideUI=false;
        PinnedStop=-1;
        Shops.Guide=-1;
        SetActorLocation(P);
        const auto View=(Shops.Clerk[Id]-P).Rotation();
        FootYaw=View.Yaw;
        Controller->SetControlRotation(FRotator(-4,FootYaw,0));
        MouseWarmup=2;
        UpdateAvatar(0);
        return true;
    }
    return false;
}

bool ASurveyWalker::ShopOpen(int Id) const
{
    return Local::Doors[Id].Open(Life?Life->Clock.Hour:17.5);
}

bool ASurveyWalker::CanWaitForShop(int Id) const
{
    return Life && FreeRoam && Driven<0 && !bDroneMode && Local::Valid(Id) &&
        Shops.Ready[Id] && Shops.Ready[Local::Other(Id)] && Shops.Book.Parcel<0 &&
        !ShopOpen(Id) && (Shops.Directory || (Shops.Chat==Id && Shops.Reply.IsEmpty()));
}

void ASurveyWalker::WaitForShop(int Id)
{
    if(!CanWaitForShop(Id)) return;
    // Match the city's hour controls. Leave the caller's clock rate, pause
    // preference, flood recording and active street traffic undisturbed.
    Life->Clock.Hour=Local::Doors[Id].Opens;
    UpdateHours();
    if(Shops.Chat==Id) TalkShop(Id);
    else PlayCue(EMissionCue::SwitchClick);
    SaveProgress(0.f,true);
}

void ASurveyWalker::TalkShop(int Id)
{
    StatusHintTimer=0;
    Shops.Selected=Id;
    Shops.Chat=Id;
    Shops.Recognised=Shops.Book.Known(Id);
    Shops.Reply.Reset();
    if(Shops.Guide==Id) Shops.Guide=-1;
    bScanning=false;
    VelocityXY=FVector::ZeroVector;
    PivotTurn={};
    HideUI=false;
    FootYaw=(Shops.Clerk[Id]-GetActorLocation()).Rotation().Yaw;
    if(ShopOpen(Id))
    {
        Shops.Gesture=.96f;
        if(Shops.Book.Visit(Id)) Shops.Save();
        PlayCue(Local::Doors[Id].District()==2?EMissionCue::Workshop:EMissionCue::ShopBell);
    }
    else PlayCue(EMissionCue::DoorLatch);
    UpdateAvatar(0);
}

void ASurveyWalker::ShopConfirm()
{
    int Id=Shops.Chat;
    if(!Local::Valid(Id)) return;
    auto& Book=Shops.Book;
    if(Shops.Reply.IsEmpty() && Book.Target()==Id)
    {
        int From=Book.Parcel;
        const bool First=!Book.Delivered(From);
        if(!Book.Give(Id)) return;
        Shops.Reply=ShopOpen(Id)?FString(Local::Stores[Id].Thanks):
            FString(TEXT("You leave the package in the night drop. The latch clicks shut."));
        Shops.Gesture=1;
        Shops.Save();
        PlayCue(EMissionCue::DoorClose);
        if(First) SetStatusHint(FString::Printf(TEXT("New stamp   ·   %d of %d deliveries"),
                                Book.Total(Book.Done),Local::Count),4.5f);
        else SetStatusHint(TEXT("Delivery complete"),3.f);
        return;
    }
    if(Shops.Reply.IsEmpty() && Book.Parcel<0 && ShopOpen(Id) && Book.Take(Id))
    {
        Shops.Guide=-1;
        Shops.Gesture=1;
        Shops.Save();
        PinnedStop=-1;
        PlayCue(EMissionCue::Pickup);
        SetStatusHint(FString::Printf(TEXT("Collected %s   ·   M then D for details"),Local::Stores[Id].Package),3.f);
    }
    Shops.Chat=-1;
    MouseWarmup=2;
}

void ASurveyWalker::CounterView(FMinimalViewInfo& Out)
{
    const int Id=Shops.Chat;
    const FVector Eye=GetActorLocation()+FVector(0,0,158.);
    const double Gaze=FPedestrians::EyeHeight(Local::Doors[Id].Look);
    FVector Target=Shops.Clerk[Id]+FVector(0,0,Gaze-20.);
    if(!ShopOpen(Id))
    {
        Target=Local::Frontage(Id,2705.);
        Target.Z=ActiveGround(Target)+115.;
    }
    // Frame the face above the dialogue, pulling back if the player
    // is standing against the door. Never turn the controller itself.
    FVector From=Eye;
    if(FVector::Dist2D(From,Target)<176.)
    {
        FVector More=Shops.Approach[Id]+FVector(0,0,158.);
        if(!Blocked(More)) From=More;
    }
    Out.Location=From;
    Out.Rotation=(Target-From).Rotation();
    Out.FOV=ShopOpen(Id)?FMath::Clamp(2.*FMath::RadiansToDegrees(atan2(93.,FVector::Dist(From,Target))),32.,58.):62.;
}

FVector ASurveyWalker::ShopDirection(FVector Here,int Id) const
{
    // Use both ends of the street for the last approach. The reverse tree
    // routes around the Southbank inlet and is cached while the goal holds.
    const auto& Door=Local::Doors[Id];
    const FVector Destination=Shops.Approach[Id];
    const FVector Normal=Local::Normal(Id),Along=Local::Tangent(Id);
    const FVector Mid=Local::Centre(Id)+Normal*4000.;
    const double Across=(Here-Mid)|Normal,Block=(Here-Mid)|Along;
    if(PrintArcade::Inside(Here.X,Here.Y))
    {
        const double Side=Destination.X>=PrintArcade::North?1.:-1.;
        return FVector(PrintArcade::North+Side*(PrintArcade::End+255.),PrintArcade::East,0.);
    }
    if(FMath::Abs(Block)<=4890. && FMath::Abs(Across)<=1450.)
    {
        if(Driven>=0 || Across<600.) return Destination;
        // Cross on a marked corner when approaching on the opposite side.
        const double Cross=Block<0.?-2890.:2890.;
        return FMath::Abs(Cross-Block)>152.?Mid+Along*Cross+Normal*1010.:Mid+Along*Cross-Normal*1010.;
    }
    // Both parties can be on different faces of the same lot. Follow the
    // sidewalk around the nearer corner without cutting through its walls.
    const FVector Offset=Here-Local::Centre(Id);
    if(Driven<0 && !bDroneMode && FMath::Abs(Offset.X)<=3650. && FMath::Abs(Offset.Y)<=3650.)
    {
        const double Side=Block<0?-1.:1.;
        FVector Corner=Local::Centre(Id)+Along*(Side*2950.);
        if((Offset|Normal)<-2600 && FMath::Abs(Block)<2700.)
            return Corner-Normal*2950.;
        if((Offset|Normal)<2750.) return Corner+Normal*2950.;
        return Destination;
    }
    const Roads::Node A{Door.I+(Door.Face==0),Door.J+(Door.Face==1)};
    const Roads::Node B=A.Next(Door.Face%2?0:1);
    auto& Path=Shops.Route;
    const int Policy=Id+(Driven>=0?Local::Count:0);
    if(Shops.Routed!=Policy)
    {
        Path.Build(A,Driven<0);
        Roads::Directions Alternate;
        Alternate.Build(B,Driven<0);
        for(int K=0;K<Roads::Count;K++)
            if(Alternate.Steps[K]>=0 && (Path.Steps[K]<0 || Alternate.Steps[K]<Path.Steps[K]))
            {Path.Next[K]=Alternate.Next[K]; Path.Steps[K]=Alternate.Steps[K];}
        Shops.Routed=Policy;
    }
    int K=Path.Join(Here.X,Here.Y);
    const auto Junction=Roads::FromIndex(K);
    if(Path.Next[K]>=0 && FMath::Max(FMath::Abs(Here.X-Junction.X()),FMath::Abs(Here.Y-Junction.Y()))<1440.)
        K=Path.Next[K];
    const auto Next=Roads::FromIndex(K);
    FVector Point(Next.X(),Next.Y(),0);
    if(Path.Steps[K]==0 && FVector::DistSquared2D(Here,Point)<FMath::Square(1960.))
        return Point+Along*FMath::Sign((Mid-Point)|Along)*1120.-Normal*1010.;
    return Point;
}
