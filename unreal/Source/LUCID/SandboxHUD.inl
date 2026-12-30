if(W->Ride.Active())
{
#include "TransitHUD.inl"
    return;
}
if(W->Seat.Active()) return;
if(W->Garage)
{
#include "GarageHUD.inl"
    return;
}
const bool Driving=W->Driven>=0;
const bool Air=W->bDroneMode;
const int Mode=Driving?2:Air?1:0;
const float Now=GetWorld()->GetTimeSeconds();
if(Mode!=LastMode) { LastMode=Mode; ModeSince=Now; }
const float Intro=1.f-FMath::SmoothStep(6.5f,7.2f,Now-ModeSince);
if(PlayerOwner->IsInputKeyDown(EKeys::Tab))
{
    const float X=Mid-356,Y=Height*.5f-269;
    Dialog(X,Y,712,538);
    Text(TEXT("Controls"),X+30,Y+23,31,White,false,true);
    EndText(TEXT("Release Tab to close"),X+682,Y+31,17,Muted);
    Rect(X+30,Y+77,652,1,Rule);
    Text(Driving?TEXT("DRIVING"):Air?TEXT("DRONE"):TEXT("ON FOOT"),X+30,Y+99,15,Green,false,true);
    Text(TEXT("CITY"),X+372,Y+99,15,Green,false,true);
    auto Row=[&](int I,const TCHAR* Key,const TCHAR* Action,bool City=false)
    {
        float L=X+(City?372:30),T=Y+135+I*(Driving?39:35);
        const float KeyWidth=Keycap(Key,L,T);
        Text(Action,L+FMath::Max(95.f,KeyWidth+10),T+3,18,White);
    };
    Row(0,TEXT("WASD"),Driving?TEXT("Drive and steer"):Air?TEXT("Fly"):TEXT("Move"));
    Row(1,TEXT("Shift"),Driving || Air?TEXT("Boost"):TEXT("Sprint"));
    Row(2,Air?TEXT("Space / C"):TEXT("Space"),Driving?TEXT("Handbrake"):Air?TEXT("Climb or descend"):TEXT("Jump"));
    if(Driving)
    {
        Row(3,TEXT("E"),TEXT("Exit when stopped"));
        Row(4,TEXT("G"),W->Circuit<0?TEXT("Start circuit"):TEXT("Cancel circuit"));
        Row(5,TEXT("C"),TEXT("Look behind"));
        Row(6,TEXT("Mouse"),TEXT("Orbit camera"));
    }
    else
    {
        Row(3,TEXT("F"),Air?TEXT("Land"):TEXT("Launch drone"));
        Row(4,TEXT("RMB"),TEXT("Scan street"));
        if(!Air) { Row(5,TEXT("E"),TEXT("Car, ride or shop")); Row(6,TEXT("B"),TEXT("Garage")); Row(7,TEXT("V"),TEXT("Switch camera")); }
        if(!Air) Row(8,TEXT("Ctrl + wheel"),TEXT("Camera distance"));
    }
    Row(0,TEXT("M"),Driving?TEXT("Map when stopped"):TEXT("City map"),true);
    Row(1,TEXT("T"),TEXT("Weather"),true);
    Row(2,TEXT("K"),TEXT("Pause city time"),true);
    Row(3,TEXT("Y"),TEXT("Time speed"),true);
    Row(4,TEXT(",  /  ."),TEXT("Change hour"),true);
    Row(5,TEXT("H"),TEXT("Hide interface"),true);
    Row(6,TEXT("Home"),TEXT("Return to Canal Ave"),true);
    if(!Driving) Row(7,TEXT("J"),TEXT("Signal Lost mission"),true);
    if(!Driving && !Air) Row(8,TEXT("C"),TEXT("Street photography"),true);
    if(!Driving && Air) Row(8,TEXT("M  G"),TEXT("Print gallery"),true);
    if(!Driving && !Air) Row(9,TEXT("M  G"),TEXT("Print gallery"));
    if(Driving) Row(7,TEXT("M  D"),TEXT("Local deliveries"),true);
    else Row(9,TEXT("M  D"),TEXT("Local deliveries"),true);
    if(!Driving && !Air) Row(10,TEXT("M  W"),TEXT("Willow Five"));
    if(Air) Row(7,TEXT("M  W"),TEXT("Willow Five"));
    if(W->Front.Enabled) Row(Driving?8:10,TEXT("Esc"),TEXT("Pause and city guide"),true);
    return;
}

// Place and clock share one small surface, even when the sky changes.
FString Time;
if(W->Life)
{
    const auto& C=W->Life->Clock;
    int Minute=int(C.Hour*60);
    const TCHAR* Weather=W->Rain>.72?TEXT("Rain"):W->Rain>.16?TEXT("Showers"):TEXT("Clear");
    Time=FString::Printf(TEXT("%02d:%02d   ·   %s"),Minute/60,Minute%60,Weather);
    if(C.Paused) Time+=TEXT("   ·   Paused");
    else if(C.Rate!=1) Time+=FString::Printf(TEXT("   ·   %dx"),C.Rate);
}
if(Air) Time+=TEXT("   ·   Drone");
float PlaceWidth=FMath::Max(Measure(Place,22,true).X,Measure(Time,17).X)+68;
Panel(28,28,PlaceWidth,72);
Dot(55,57,9,Green);
Dot(55,57,6,Ink);
Dot(55,57,2.5,Green);
Stroke(48,62,55,72,2,Green);
Stroke(62,62,55,72,2,Green);
Text(Place,78,40,22,White,false,true);
Text(Time,78,68,17,Muted);

if(W->bScanning)
{
    const FString Readout=W->bScanHit?FString::Printf(TEXT("%.0f mm   ·   %.1f m"),
        W->LayoutMode?W->ScanLevelMm:W->ScanRaisedMm,W->ScanDistM):W->ScanStatus;
    Dot(Mid,Height*.5f,4,Navy);
    Dot(Mid,Height*.5f,2,White);
    Notice(Readout,Height*.5f+68);
    return;
}

float Base=Height-30;
int Kind=0;
int Station=W->NearbyService(Kind);
const int Merchant=W->ShopNear();
const int ShopGoal=W->Shops.Target();
if(W->WillowGame.Near(*W))
{
    Base=PromptBox(TEXT("E"),FWillowMatch::Evening(*W)?TEXT("Play Willow Five under lights"):TEXT("Play Willow Five"),Base);
}
else if(int Print=W->ClosestPrint(); Print>=0)
{
    const FString Action=W->Photo.Prints[Print].IsEmpty()?
        FString(TEXT("Photograph "))+Chroma::Names[Print]:
        W->Showing() && W->Mounted==15?FString(TEXT("Collect Night Edition")):FString(TEXT("View your contact sheet"));
    Base=PromptBox(TEXT("E"),Action,Base);
}
else if(Merchant>=0)
{
    const bool Open=W->ShopOpen(Merchant);
    const auto& Owner=Local::Stores[Merchant];
    const FString Action=W->Shops.Book.Target()==Merchant?
        (Open?FString(TEXT("Deliver to "))+Owner.Name:FString(TEXT("Use the night drop"))):
        (Open?FString(TEXT("Talk to "))+Owner.Name:FString(TEXT("Check opening hours")));
    Base=PromptBox(TEXT("E"),Action,Base);
}
else if(Station>=0)
{
    const int Line=Station%Roads::HubCount;
    const bool Ready=W->Motion->Service(Line,Kind).WaitingAt(Station);
    const FString Service=Kind?FString(TEXT("taxi")):FString(Districts::BusLines[Line]);
    const FString Action=FString(Ready?TEXT("Board "):TEXT("Wait for "))+Service+
        TEXT(" to ")+Districts::Stops[Roads::Opposite(Station)];
    Base=PromptBox(TEXT("E"),Action,Base);
}
else if(!Driving && W->NearbyCar>=0)
    Base=PromptBox(TEXT("E"),TEXT("Drive ")+W->VehicleName(W->NearbyCar),Base);
if(ShopGoal>=0 && W->Circuit<0 && Merchant!=ShopGoal)
{
    const FVector Aim=W->ShopDirection(Here,ShopGoal);
    const double Angle=FRotator::NormalizeAxis((Aim-Here).Rotation().Yaw-
        (Driving?W->CarYaw+W->Orbit+(W->LookBack?180.:0.):W->GetControlRotation().Yaw));
    const float X=Width-329,Y=W->PinnedStop>=0?111:28;
    Panel(X,Y,301,72);
    Pointer(X+28,Y+36,Angle,11,Gold);
    Text(FString::Printf(TEXT("%s   ·   %.0f m"),W->Shops.Book.Parcel>=0?TEXT("Delivery"):TEXT("Pickup"),
        FVector::Dist2D(Here,W->Shops.Approach[ShopGoal])*.01),X+55,Y+12,16,Muted);
    Text(FString::Printf(TEXT("%d   %s"),Local::Doors[ShopGoal].Number(),Local::Stores[ShopGoal].Shop),
         X+55,Y+36,20,Gold,false,true);
}
if(W->StatusHintTimer>0 && !W->StatusHint.IsEmpty())
    Notice(W->StatusHint,Base,FMath::SmoothStep(0.f,.36f,W->StatusHintTimer));
else if(Districts::Radius(Here)>97500) Notice(TEXT("City boundary"),Base);

if(Driving)
{
    const float Left=Width-242,Top=Height-144;
    Panel(Left,Top,214,116);
    Text(W->VehicleName(W->Driven),Left+18,Top+14,17,Muted);
    const double Kph=FMath::Abs(W->Speed)*.036;
    Text(FString::FromInt(FMath::RoundToInt(Kph)),Left+16,Top+34,48,White,false,true);
    EndText(W->Speed<-3?TEXT("R   km/h"):TEXT("km/h"),Left+196,Top+58,18,Muted);
    // A lightning mark and a single thin track replace the debug meter.
    const auto Tint=W->Boosting?Gold:Green;
    Stroke(Left+26,Top+87,Left+20,Top+95,2,Tint);
    Stroke(Left+20,Top+95,Left+29,Top+95,2,Tint);
    Stroke(Left+29,Top+95,Left+23,Top+103,2,Tint);
    Round(Left+39,Top+93,157,4,2,Rule);
    Round(Left+39,Top+93,157*W->Boost,4,2,Tint);
    if(W->PassChain)
    {
        Panel(Left,Top-56,214,46);
        Text(FString::Printf(TEXT("Clean pass  ×%d    +22%%"),W->PassChain),Left+17,Top-44,18,Green);
        Round(Left+15,Top-17,184*W->ChainWindow/6,3,1.5,Green);
    }
    if(W->Circuit>=0)
    {
        const float X=Width-304;
        Panel(X,28,276,102);
        Text(W->RaceName,X+17,41,21,White,false,true);
        if(W->Gate)
        {
            Text(FString::Printf(TEXT("%.2f s"),W->RaceTime),X+17,68,24,Green,false,true);
            EndText(FString::Printf(TEXT("%d / %d"),W->Gate,W->Gates.Num()),X+258,71,18,White);
        }
        else Text(TEXT("Drive to the start"),X+17,68,19,Green);
        Text(W->BestLap>0?FString::Printf(TEXT("Best  %.2f s"),W->BestLap):FString(TEXT("First attempt")),X+17,99,16,Muted);
#include "CircuitHUD.inl"
    }
}
// Show just the contextual shortcuts on entry. Tab is always available.
if(W->Circuit<0)
{
    if(Intro>0)
    {
        const TCHAR* First=Driving?TEXT("G"):Air?TEXT("F"):TEXT("B");
        const TCHAR* Action=Driving?TEXT("Circuit"):Air?TEXT("Land"):TEXT("Garage");
        Panel(28,Height-74,Mode==0?418:301,46,Intro);
        float NX=HintKey(First,Action,41,Height-64,Intro);
        if(Mode==0) NX=HintKey(TEXT("C"),TEXT("Camera"),NX,Height-64,Intro);
        NX=HintKey(TEXT("M"),TEXT("Map"),NX,Height-64,Intro);
        HintKey(TEXT("Tab"),TEXT("Controls"),NX,Height-64,Intro);
    }
    else if(!Driving || FMath::Abs(W->Speed)<95.)
    {
        Panel(28,Height-71,W->Front.Enabled?265:135,43,.86f);
        float More=HintKey(TEXT("Tab"),TEXT("Controls"),40,Height-62,.94f);
        if(W->Front.Enabled) HintKey(TEXT("Esc"),TEXT("City guide"),More,Height-62,.94f);
    }
}
