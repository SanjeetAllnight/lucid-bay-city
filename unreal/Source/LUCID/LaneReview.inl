// Packaged review of the full path from a relocated garage car to the
// visible traffic body. Uses a single wet arterial in Foundry East.
static constexpr Roads::Node StartNode{6,8};
static constexpr int Index=Street::Count-1;
static int Stalled=INDEX_NONE;
static bool Clear=true,Depart=false,Pass=false,Return=false;
auto& Driver=Motion->Flow.Cars[Index];
if(Frame==0)
{
    WeatherMode=3;
    Life->Clock.Paused=true;
    Life->Clock.Hour=18.1;
    HideUI=true;
    ThirdPerson=false;
    bDroneMode=true;
    for(int I=0;I<Motion->AtCurb.Num();I++)
        if(Motion->AtCurb[I].Model==Fleet::Taxi) { Stalled=I;break; }
    if(Stalled<0)
    {
        UE_LOG(LogTemp,Error,TEXT("LUCID LANES FAIL no taxi"));
        PC->ConsoleCommand(TEXT("quit")); return;
    }
    ReleaseParkingLights(Stalled);
    auto& Cab=Motion->AtCurb[Stalled];
    Cab.Forward=FVector::ForwardVector;
    Cab.Position=FVector(StartNode.X()+4000.,StartNode.Y()+187.,0);
    Cab.Position.Z=ActiveGround(Cab.Position);
    Cab.Body->SetWorldLocationAndRotation(Cab.Position,FRotator::ZeroRotator);
    Cab.Paint->SetScalarParameterValue(TEXT("Heading"),0);
    Cab.Paint->SetScalarParameterValue(TEXT("RunningLights"),.7);
    Driver.From=StartNode;
    Driver.Goal={9,8};
    Driver.Dir=Driver.Out=0;
    Driver.Speed=495.;
    Driver.Cruise=1220.;
    Driver.Along=Street::Exit+36.;
    Driver.Locate(Driver.Along,Driver.Body);
    FVector Eye=Cab.Position+FVector(-895.,912.,795.);
    SetActorLocation(Eye);
    PC->SetControlRotation((Cab.Position+FVector(0,155,60)-Eye).Rotation());
}
const auto& Stopped=Motion->AtCurb[Stalled];
Weather(Dt);
Life->Tick(Dt);
Pedestrians->Tick(Dt,Rain,GetActorLocation());
Motion->Tick(Dt,Rain);
const Street::VehicleFootprint Stop{{Stopped.Position.X,Stopped.Position.Y,1.,0.},243.,99.,2.};
Clear &= !Stop.Touches(Driver.Body,Driver.Half()+20.,Driver.Width()+20.);
Depart |= Driver.Indicator==1;
Return |= Driver.Indicator==-1;
if(!Pass && Driver.Along>3960.)
{
    Pass=true;
    const auto* Body=Motion->Cars[Index].Body;
    Clear &= Body && Body->IsVisible() && FMath::Abs(Body->GetComponentLocation().Y-StartNode.Y()-Roads::OuterOffset)<1.;
    FScreenshotRequest::RequestScreenshot(TEXT("ServiceLanes.png"),false,false);
}
if(Driver.Along>=Street::Entry-320. || Frame>755)
{
    const bool Good=Clear && Depart && Pass && Return && Driver.Lanes.Bypass &&
        FMath::Abs(Driver.Y()-StartNode.Y()-187.)<1.;
    UE_LOG(LogTemp,Display,TEXT("LUCID LANES %s clear=%d signal=%d pass=%d merge=%d along=%.1f"),
        Good?TEXT("PASS"):TEXT("FAIL"),Clear,Depart,Pass,Return,Driver.Along);
    PC->ConsoleCommand(TEXT("quit"));return;
}
++Frame;
return;
