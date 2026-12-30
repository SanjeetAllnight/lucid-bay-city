// Street corners and aerial views deliberately outside the landmark lots.
struct Shot { double North,East,Height,Pitch,Yaw,Hour,Rainfall; };
static constexpr Shot Views[]={
    {-6100,195,0,8,0,12,0}, {-6100,195,0,8,0,22,1},
    {-3820,-317,0,24,-43,16,0}, {5200,-510,0,17,-42,9,0},
    {60600,15600,0,23,42,9,0}, {60200,-8600,7120,-20,18,16,0},
    {20500,63850,0,12,41,10,0}, {19500,63600,3470,-23,39,17,0},
    {-67600,8200,0,15,44,10,0}, {-67400,8000,4340,-26,37,17,0},
    {13400,-63850,0,11,37,16,0}, {11500,-64000,3170,-25,41,13,0},
    {-27500,39990,0,9,27,18,0},{61100,17200,0,4,33,19,1},
    {-19200,16100,8050,-26,29,16,0}
};
int K=Frame/58;
if(K>=UE_ARRAY_COUNT(Views)) { PC->ConsoleCommand(TEXT("quit"));return; }
const auto& R=Views[K];
FVector P(R.North,R.East,0);
P.Z=ActiveGround(P)+R.Height;
SetActorLocation(P);
PC->SetControlRotation(FRotator(R.Pitch,R.Yaw,0));
Life->Clock.Hour=R.Hour;
Rain=R.Rainfall;
WeatherMode=Rain>.5?1:2;
Weather(Dt);
Life->Tick(Dt);
Pedestrians->Tick(Dt,Rain,P);
Motion->Tick(Dt,Rain);
HideUI=true;
if(++Frame%58==55)
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Envelope%02d.png"),K),false,false);
return;
