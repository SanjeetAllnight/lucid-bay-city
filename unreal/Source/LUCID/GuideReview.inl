// Development artwork capture. Each page gets a landscape still of the
// playable level. The shipped guide needs no extra viewport or scene capture.
constexpr int Hold=66;
const int Index=Frame/Hold;
if(Index>=2*CityBook::Count) { PC->ConsoleCommand(TEXT("quit"));return; }
int K=Index%CityBook::Count;
const bool Second=Index>=CityBook::Count;
const int T=Frame%Hold;
if(!T)
{
    HideUI=true;
    ResetWalk();
    ThirdPerson=false;
    SandboxActive=false;
    Front.Fov=57;
    Life->Clock.Hour=Second?19.25:17.25;
    WeatherMode=Second?1:3;
    Rain=Second?.89:.21;
}
auto View=[&](FVector Eye,FVector Subject,float Angle)
{
    Front.Eye=Eye;
    Front.Fov=Angle;
    Front.Lens=(Subject-Eye).Rotation();
    PC->SetControlRotation(Front.Lens);
    SetActorLocation(Eye-FVector(0,0,174));
};
switch(K)
{
case CityBook::Prints:
{
    const auto Sign=Chroma::Sign(Chroma::Lab);
    View(Sign+FVector(Second?-1100:-1450,Second?390:-456,-185),Sign-FVector(0,0,90),Second?54:65);
    break;
}
case CityBook::Parcels:
{
    int Id=Second?9:2;
    Life->Clock.Hour=Second?18.5:17.;
    const FVector P=Shops.Clerk[Id];
    View(P+Local::Normal(Id)*183.+Local::Tangent(Id)*(Second?119.:-138.)+FVector(0,0,151),
         P+FVector(0,0,138)+Local::Tangent(Id)*23.,48);
    break;
}
case CityBook::Lines:
case CityBook::Tracks:
{
    const bool Bus=K==CityBook::Lines;
    const auto& C=Motion->ReviewCar(Bus?Fleet::Bus:Fleet::Garnet);
    FVector P(C.X(),C.Y(),0.);
    P.Z=ActiveGround(P);
    const FVector F(C.Body.FX,C.Body.FY,0),R(-F.Y,F.X,0);
    const auto Eye=P+F*(Bus?810.:Second?-496.:425.)-R*(Bus?750.:360.)+
         FVector(0,0,Bus?161.:Second?89.:101.);
    View(Eye,P+FVector(0,0,Bus?139.:75.),56);
    break;
}
case CityBook::Goals:
    Life->Clock.Hour=Second?16.:18.35;
    if(T==3 && WillowGame.Visit(*this)) WillowGame.Enter(*this);
    if(T>=3)
    {
        auto& Play=WillowGame.Game;
        Play.Aim={-74.,86.};
        if(T==24) Play.Charge();
        if(T==43) Play.Strike(Rain);
        WillowGame.Tick(*this,1.f/30.f,PC);
        HideUI=true;
        if(Second)
        {
            auto Root=FWillowMatch::World(Willow::Spots[0]);
            View(Root+FVector(-365,168,73),Root+FVector(0,-39,79),57);
        }
    }
    break;
case CityBook::Dispatch:
{
    FVector Target=Second?Bay::WestRelayPos:Bay::Sites[0];
    Life->Clock.Hour=Second?19.1:18;
    Target.Z=ActiveGround(Target)+134.;
    View(Target+FVector(Second?-116:234,Second?237:-463,25.),Target,54);
    break;
}
case CityBook::Edition:
{
    Life->Clock.Hour=20.;
    FVector Door(PrintArcade::North-PrintArcade::End,PrintArcade::East,0);
    Door.Z=ActiveGround(Door);
    View(Door+FVector(Second?520:-760,Second?-122:110,158),Door+FVector(Second?1130:0,0,Second?160:224),Second?78:74);
    break;
}
}
Weather(Dt);Life->Tick(Dt);UpdateHours();
Pedestrians->Tick(Dt,Rain,GetActorLocation());
Motion->Tick(Dt,Rain);
if(T==(K==CityBook::Goals?(Second?57:56):62))
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Guide%02d.png"),Index),false,false);
++Frame;
return;
