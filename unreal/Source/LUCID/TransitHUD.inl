const auto& Ride=W->Ride;
const int Line=Ride.Stop%Roads::HubCount;
const auto& Vehicle=W->Motion->Service(Line,Ride.Kind);
const bool Seated=Ride.Aboard();
const bool Doors=!Seated && Vehicle.WaitingAt(Ride.Stop);
const auto Accent=Ride.Kind?Gold:Green;
const TCHAR* Name=Ride.Kind?TEXT("Taxi"):Districts::BusLines[Line];
const int Target=Roads::Opposite(Ride.Stop);
const FString To=FString(TEXT("To "))+Districts::Stops[Target];
FString State;
if(Doors) State=TEXT("Boarding");
else if(!Seated) State=Street::Until(Vehicle,Ride.Stop)<6800?TEXT("Approaching"):TEXT("Waiting at ")+FString(Districts::Stops[Ride.Stop]);
else if(Ride.Requested) State=TEXT("Leaving at the next safe curb");
else if(Vehicle.WaitingAt(Ride.Stop)) State=TEXT("Doors closing");
else if(Street::Until(Vehicle,Target)<5300.) State=TEXT("Arriving");
else if(Vehicle.Speed<5.) State=TEXT("Waiting for traffic");
else State=FString::Printf(TEXT("On board   ·   %.0f km/h"),Vehicle.Speed*.036);
if(Ride.Express) State+=TEXT("   ·   Fast");
const float A=FMath::Max(Measure(To,22,true).X,Measure(State,17).X)+105;
Panel(28,28,A,91);
Round(43,43,54,44,9,Accent);
Text(Name,70,55,20,Ink,true,true);
Text(To,111,41,22,White,false,true);
Text(State,111,69,17,Muted);
const float LineX=48,LineW=A-40;
Round(LineX,101,LineW,3,1.5,Rule);
const float Fraction=Seated?Ride.Progress(Vehicle):0;
Round(LineX,101,LineW*Fraction,3,1.5,Accent);
Dot(LineX+LineW,102.5f,4,Muted);
Dot(LineX+LineW*Fraction,102.5f,5,Accent);
if(!Doors)
{
    const FString Quick=Ride.Express?TEXT("Normal speed"):TEXT("Fast forward");
    const bool Help=PlayerOwner->IsInputKeyDown(EKeys::Tab);
    const float X=28,Y=Height-75;
    float End=X+15;
    auto Keys=[&](bool Draw){
        End=X+15;
        auto Show=[&](const FString& Key,const FString& Label){
            if(Draw) End=HintKey(Key,Label,End,Y+11);
            else End+=FMath::Max(26.f,float(Measure(Key,15,true).X)+15.f)+28+Measure(Label,17).X;
        };
        Show(TEXT("Space"),Quick);
        if(Seated) Show(TEXT("V"),Ride.Window?TEXT("Follow"):TEXT("Window"));
        if(!Ride.Requested) Show(TEXT("E"),Seated?TEXT("Get off early"):TEXT("Cancel"));
        if(Help) {Show(TEXT("Mouse"),TEXT("Look"));Show(TEXT("Home"),TEXT("Canal Ave"));}
    };
    Keys(false);
    Panel(X,Y,End-X-5,47);
    Keys(true);
}
if(W->StatusHintTimer>0) Notice(W->StatusHint,Height-105);
