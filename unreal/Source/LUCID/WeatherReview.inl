// Opt-in visual review. Same road, rain stops, asphalt drains. The last
// two angles put the lens below a canopy and at full third-person zoom.
constexpr int Hold=46;
const int Shot=Frame/Hold, Local=Frame%Hold;
if(Shot>=5) { PC->ConsoleCommand(TEXT("quit"));return; }
if(Local==0)
{
    SandboxActive=FreeRoam=true;
    ThirdPerson=Shot==4;
    FollowLength=1620.;
    CameraDistance=0;
    Life->Clock.Hour=17.65;
    WeatherMode=Shot==1 || Shot==2?2:1;
    Rain=WeatherMode==1?1:0;
    StormFrame=0;
    WeatherTimer=0;
    if(Shot==1) Surface.Advance(5.,0.,.5,false);
    else if(Shot==2) Surface.Advance(105.,0.,.5,false);
    else Surface.Advance(60.,1.,.5,false);
    FVector P=Shot==3?FVector(-4997,1180,0):Bay::Start;
    P.Z=ActiveGround(P);
    SetActorLocation(P);
    PC->SetControlRotation(Shot==3?FRotator(-6,-72,0):FRotator(-8,5,0));
    HideUI=true;
}
Weather(Dt);
Life->Tick(Dt);
Pedestrians->Tick(Dt,Rain,GetActorLocation());
Motion->Tick(Dt,Rain);
UpdateAvatar(Dt);
if(Local==Hold-3)
{
    FVector Eye=GetActorLocation()+ViewOffset;
    UE_LOG(LogTemp,Display,TEXT("WEATHER view=%d lens=%s cover=%d damp=%.3f pool=%.3f floodFrame=%.1f"),
        Shot,*Eye.ToString(),int(Sheltered(Eye)),Surface.Damp,Surface.Pool,StormFrame);
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("WeatherCheck%d.png"),Shot),false,false);
}
++Frame;
return;
