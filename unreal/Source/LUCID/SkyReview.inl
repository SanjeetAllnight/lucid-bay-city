// Four skyline conditions and two street finishes under the same clock.
struct SkyView { double Hour,Storm,Pitch,Yaw; };
constexpr SkyView Route[]={
    {12,0,22,-17},{17.85,0,12,71},{12,1,16,-17},{22,0,19,133},
    {14,0,-18,0},{17.5,1,9,32}};
constexpr int Hold=48;
const int Slot=Frame/Hold;
if(Slot>=UE_ARRAY_COUNT(Route)){PC->ConsoleCommand(TEXT("quit"));return;}
const auto& View=Route[Slot];
FVector P=Bay::Start;
P.Z=ActiveGround(P)+(Slot<4?16000.:0.);
SetActorLocation(P);
PC->SetControlRotation(FRotator(View.Pitch,View.Yaw,0));
Life->Clock.Hour=View.Hour;
Rain=View.Storm;
WeatherMode=Rain>0?1:2;
Weather(Dt);
Life->Tick(Dt);
Pedestrians->Tick(Dt,Rain,P);
Motion->Tick(Dt,Rain);
HideUI=true;
if(++Frame%Hold==Hold-2)
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Sky%02d.png"),Slot),false,false);
return;
