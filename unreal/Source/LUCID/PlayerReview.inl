// Optional close-up and motion check in the actual street light.
struct PlayerView { double Arm,Yaw,Hour,Pitch,Speed; };
static constexpr PlayerView Views[]={
    {321,0,16.5,0,0}, {157,166,15,14,0}, {166,12,16,12,0},
    {340,140,16,-1,199}, {372,74,16,1,531}, {321,0,18,3,199},
    {1000,0,17,2,0}, {1620,0,17,2,0}
};
constexpr int Hold=35;
const int Shot=Frame/Hold;
if(Shot>=UE_ARRAY_COUNT(Views)){ PC->ConsoleCommand(TEXT("quit")); return; }
const auto& View=Views[Shot];
FVector P=Bay::Start;
P.X+=View.Speed*(Frame%Hold)/30.;
P.Z=ActiveGround(P);
SetActorLocation(P);
SandboxActive=true;
ThirdPerson=true;
if(Frame%Hold==0) CameraDistance=0;
FollowLength=View.Arm;
FootYaw=0;
PC->SetControlRotation(FRotator(View.Pitch,View.Yaw,0.));
WeatherMode=Shot==5?1:2;
Rain=Shot==5?1:0;
Life->Clock.Hour=View.Hour;
Weather(Dt);
Life->Tick(Dt);
Pedestrians->Tick(Dt,Rain,P);
Motion->Tick(Dt,Rain);
UpdateAvatar(Dt,FVector(View.Speed*Dt,0,0));
HideUI=true;
if(Frame%Hold==Hold-3)
{
    Pedestrians->Report();
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Surveyor%02d.png"),Shot),false,false);
}
++Frame;
return;
