// A short, optional visual check. Use the normal player, camera, asynchronous
// neighbourhood, clock and fleet paths. Inspect the same entrance on return.
struct DetailPose
{
    int I,J;
    double Arm,Yaw,Hour;
};
static constexpr DetailPose Poses[]={
    {0,0,321,0,16.5}, {0,0,173,166,15}, {0,0,760,0,16.5}, {0,0,1620,0,16.5},
    {0,5,0,172,17}, {8,2,0,171,18.5}, {2,8,0,174,14},
    {-9,2,0,173,17.6}, {1,-8,0,170,16.5}, {1,-6,0,173,16.5},
    {1,-8,0,170,16.5}, {0,5,0,172,17}
};
constexpr int Hold=40;
const int Shot=Frame/Hold;
if(Shot>=UE_ARRAY_COUNT(Poses))
{
    UCitySurfaceComponent::Report(this);
    PC->ConsoleCommand(TEXT("quit"));
    return;
}
const auto& Pose=Poses[Shot];
FVector P=Pose.Arm>0?Bay::Start:FVector(CityPlan::North(Pose.I)+3570.,CityPlan::East(Pose.J)+180.,0.);
P.Z=ActiveGround(P);
SetActorLocation(P);
SandboxActive=true;
ThirdPerson=Pose.Arm>0;
if(Frame%Hold==0) CameraDistance=0;
FollowLength=Pose.Arm;
FootYaw=0;
PC->SetControlRotation(FRotator(Pose.Arm>0?3.:1.,Pose.Yaw,0.));
WeatherMode=2;
Rain=0;
Life->Clock.Hour=Pose.Hour;
Weather(Dt);
Life->Tick(Dt);
Pedestrians->Tick(Dt,Rain,P);
Motion->Tick(Dt,Rain);
UpdateAvatar(Dt);
HideUI=true;
if(Frame%Hold==Hold-3)
{
    StreetDetail.Report();
    Pedestrians->Report();
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("StreetDetail%02d.png"),Shot),false,false);
}
++Frame;
return;
