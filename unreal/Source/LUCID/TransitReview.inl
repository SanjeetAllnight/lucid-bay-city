// Opt-in controller walk-through with the real fleet. Use a fresh world.
++Frame;
static bool Okay=true;
auto Expect=[&](bool Good,const TCHAR* What){
    if(!Good) UE_LOG(LogTemp,Error,TEXT("LUCID RIDE failed %s frame=%d"),What,Frame);
    Okay &= Good;
};
if(Frame==1)
{
    for(int Id=0;Id<Roads::StopCount;++Id)
    {
        for(int Kind:{0,1})
        {
            FVector P;
            const bool Good=FindPlatform(Id,Kind,P,false);
            Expect(Good,TEXT("boarding point"));
            if(Good)
            {
                SetActorLocation(P);
                int Match=0;
                Expect(NearbyService(Match)==Id && Match==Kind,TEXT("platform prompt"));
                const auto Shelter=Roads::Platform(Id,2520,800);
                Expect(Sheltered(FVector(Shelter.X,Shelter.Y,ActiveGround(P)+145)),TEXT("shelter"));
            }
            UE_LOG(LogTemp,Display,TEXT("LUCID platform=%d kind=%d clear=%d"),Id,Kind,int(Good));
        }
    }
    ResetWalk();
    Life->Clock.Paused=true;
    WeatherMode=2;
}
static FKey Held;
auto Tap=[&](FKey K,bool Down)
{
    PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
        FInputDeviceId::CreateFromInternalId(0),K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    Held=Down?K:FKey();
};
if(Held.IsValid()) Tap(Held,false);
auto Snap=[&](const TCHAR* File){ FScreenshotRequest::RequestScreenshot(File,false,false); };
if(Frame==10) Tap(EKeys::M,true);
if(Frame==19) Snap(TEXT("TransitMap.png"));
if(Frame==22) Tap(EKeys::SpaceBar,true);
if(Frame==25) Expect(!CityMap && NearbyService(RouteKind)==0,TEXT("visit M1"));
if(Frame==57) Snap(TEXT("TransitCurb.png"));
if(Frame==59) Tap(EKeys::E,true);
if(Frame==63) Expect(Ride.Active(),TEXT("start trip"));
static int SeatedFrames=0,Arrived=0;
static bool TaxiSeated=false,PullOver=false;
if(Ride.Aboard())
{
    ++SeatedFrames;
    if(SeatedFrames==26) Snap(TEXT("TransitView.png"));
    if(SeatedFrames==32 || SeatedFrames==79) Tap(EKeys::V,true);
    if(SeatedFrames==74) Snap(TEXT("TransitWindow.png"));
    if(SeatedFrames==85) Tap(EKeys::SpaceBar,true);
}
if(SeatedFrames>0 && !Ride.Active())
{
    int Kind=0;
    ++Arrived;
    if(Arrived==1)
    {
        Expect(!Blocked(GetActorLocation()) && NearbyService(Kind)==Roads::HubCount && Kind==0,TEXT("arrive at Milk Glass"));
        UE_LOG(LogTemp,Display,TEXT("LUCID RIDE arrived after %d frames"),Frame);
    }
    if(Arrived==26) Snap(TEXT("TransitArrival.png"));
    if(Arrived==30) Tap(EKeys::M,true);
    if(Arrived==34) Tap(EKeys::Right,true);
    if(Arrived==37) Tap(EKeys::SpaceBar,true);
    if(Arrived==40) Tap(EKeys::E,true);
}
if(Arrived>=40 && Ride.Active() && Ride.Kind==1)
{
    if(!Ride.Aboard() && !Ride.Express && PlatformSteps.IsEmpty() && !Held.IsValid()) Tap(EKeys::SpaceBar,true);
    const auto& Cab=Motion->Flow.Cars[Ride.Vehicle()];
    if(Ride.Aboard() && Cab.Speed>150. && !Cab.AtCurb() && !TaxiSeated)
    {
        TaxiSeated=true;
        Tap(EKeys::E,true);
    }
    if(TaxiSeated && Cab.ExtraStop) PullOver=true;
    if(Ride.Aboard() && Ride.Requested && !Ride.Express && Ride.Elapsed>.73) Tap(EKeys::SpaceBar,true);
}
if(Arrived>47 || Frame>2100)
{
    Expect(Arrived>47 && TaxiSeated && !Blocked(GetActorLocation()),TEXT("return to a safe curb"));
    UE_LOG(LogTemp,Display,TEXT("LUCID RIDE taxi pull-over=%d"),int(PullOver));
    Expect(PullOver,TEXT("taxi reached an intermediate curb"));
    UE_LOG(LogTemp,Display,TEXT("LUCID RIDE %s frame=%d"),Okay?TEXT("PASS"):TEXT("FAIL"),Frame);
    PC->ConsoleCommand(TEXT("quit"));return;
}
