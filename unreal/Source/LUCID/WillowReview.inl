// Isolated five-kick controller walkthrough. Use a fixed 30 Hz simulation.
++Frame;
static bool Okay=true;
auto Expect=[&](bool Good,const TCHAR* Step)
{
    if(!Good) UE_LOG(LogTemp,Error,TEXT("LUCID WILLOW failed %s frame=%d"),Step,Frame);
    Okay&=Good;
};
auto Key=[&](FKey K,int At,int Length=1)
{
    if(Frame==At || Frame==At+Length)
        PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
            K,Frame==At?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
};
auto Image=[&](int At,const TCHAR* Path)
{
    if(Frame==At) FScreenshotRequest::RequestScreenshot(Path,false,false);
};
auto& Round=WillowGame.Game;
static int Crowd=0,Fans=0;
Crowd=FMath::Max(Crowd,Pedestrians->PitchSpectators());
Fans=FMath::Max(Fans,Pedestrians->PitchSpectators(true));
if(Frame==1)
{
    WeatherMode=3;
    Life->Clock.Paused=true;Life->Clock.Hour=18.25;
}
Key(EKeys::M,12);
Image(20,TEXT("ServiceWillowMap.png"));
Key(EKeys::W,23);
if(Frame==28) Expect(!CityMap && WillowGame.Near(*this) && !Blocked(GetActorLocation()),TEXT("pitch arrival"));
Image(51,TEXT("ServiceWillowEntry.png"));
Key(EKeys::E,53);
if(Frame==56) Expect(Round.Ready() && Round.Lights,TEXT("under lights"));
Key(EKeys::Tab,63,9);
Image(67,TEXT("ServiceWillowTips.png"));
Image(77,TEXT("ServiceWillowAim.png"));
Key(EKeys::A,78,12);
Key(EKeys::S,78,4);
for(int K=0;K<Willow::Count;K++)
{
    int At=82+K*100;
    if(Frame==At)
    {
        Expect(Round.Index==K && Round.Ready() && !StaticBlocked(GetActorLocation()),TEXT("clear spot"));
        if(K>=1)
        {
            double Arrival=.70+Willow::Windup+Willow::Spots[K].D/1840.;
            Round.Aim=Round.Target(Round.Time+Arrival);
        }
    }
    Key(K==1?EKeys::LeftMouseButton:EKeys::SpaceBar,At,21);
    if(Frame==At+10) Expect(Round.Phase==Willow::Stage::Loading,TEXT("charge"));
    if(Frame==At+38) Expect(Round.Phase==Willow::Stage::Flight,TEXT("ball flight"));
}
Image(101,TEXT("ServiceWillowPower.png"));
Image(111,TEXT("ServiceWillowKick.png"));
Image(121,TEXT("ServiceWillowFlight.png"));
Image(137,TEXT("ServiceWillowNet.png"));
Key(EKeys::V,178);
Image(196,TEXT("ServiceWillowClose.png"));
Key(EKeys::V,260);
Image(391,TEXT("ServiceWillowFar.png"));
Image(490,TEXT("ServiceWillowFinal.png"));
Image(580,TEXT("ServiceWillowScore.png"));
if(Frame==583)
{
    UE_LOG(LogTemp,Display,TEXT("LUCID Willow sideline fans=%d reacted=%d"),Crowd,Fans);
    Expect(Crowd>0 && Fans>0,TEXT("spectators followed the shot"));
    TArray<FString> Lines;
    Expect(Round.Phase==Willow::Stage::End && Round.Goals==5 && Round.Bullseyes>=4,TEXT("five goals"));
    Expect(WillowGame.Saved && FFileHelper::LoadFileToStringArray(Lines,*WillowGame.File) &&
        Lines.Num()==3 && Lines[1]==TEXT("0") && Lines[2]==FString::FromInt(Round.Score),TEXT("separate record"));
    Life->Clock.Hour=13.25;
}
Key(EKeys::Enter,586);
if(Frame==591) Expect(Round.Ready() && !Round.Lights && Round.Score==0,TEXT("open play restart"));
Image(617,TEXT("ServiceWillowDay.png"));
Key(EKeys::Escape,621);
if(Frame==631)
{
    Expect(!Round.Active() && !Blocked(GetActorLocation()) && !CityMap && !HideUI,TEXT("return to street"));
    UE_LOG(LogTemp,Display,TEXT("LUCID WILLOW %s points=%d"),Okay?TEXT("PASS"):TEXT("FAIL"),WillowGame.Best[1]);
    PC->ConsoleCommand(TEXT("quit"));return;
}
