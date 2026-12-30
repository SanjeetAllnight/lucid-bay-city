// End-to-end interaction check for the title and city guide in development.
// Uses PlayerFiles' disposable save root, even when launched by a real player.
++Frame;
using PageType=ECityPage;
using Opt=CityBook::Options;
using Book=CityBook::Log;
static bool OK=true;
static double PausedHour=0.,BeforePause=0.;
auto Check=[&](bool Result,const TCHAR* Note)
{
    if(!Result) UE_LOG(LogTemp,Error,TEXT("LUCID FRONT FAIL %s at %d"),Note,Frame);
    OK&=Result;
};
auto Tap=[&](int At,FKey Key)
{
    if(Frame==At || Frame==At+1)
        PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
            Key,Frame==At?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
};
auto Picture=[&](int At,const TCHAR* Name)
{
    if(Frame==At) FScreenshotRequest::RequestScreenshot(FString(TEXT("Front"))+Name+TEXT(".png"),false,false);
};
Picture(48,TEXT("Title"));
Tap(51,EKeys::Down);Tap(54,EKeys::Enter);
Picture(62,TEXT("Guide"));
if(Frame==64) Check(Front.Title && Front.Page==PageType::Guide,TEXT("guide"));
for(int I=1;I<CityBook::Count;I++)
{
    Tap(65+I*9,EKeys::Down);
    if(Frame==71+I*9) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("FrontGuide%d.png"),I),false,false);
}
Tap(132,EKeys::P);Picture(136,TEXT("Pass"));
Tap(139,EKeys::Enter);Tap(146,EKeys::Escape);Tap(149,EKeys::Escape);
Tap(152,EKeys::Down);Tap(155,EKeys::Enter);Tap(157,EKeys::Right);Picture(161,TEXT("Help"));
Tap(163,EKeys::Escape);Tap(166,EKeys::Down);Tap(169,EKeys::Enter);
Tap(172,EKeys::Right);Picture(175,TEXT("Options"));Tap(177,EKeys::Left);
for(int I=0;I<4;I++) Tap(181+I*3,EKeys::Down);
Tap(193,EKeys::Left);
if(Frame==196) Check(Front.Preferences[Opt::Volume]==7 && Front.Preferences[Opt::Graphics]==0 && !Front.OptionsFailed,
                     TEXT("settings commit"));
Tap(198,EKeys::Escape);Tap(201,EKeys::Down);Tap(204,EKeys::Enter);
Picture(209,TEXT("Credits"));
Tap(211,EKeys::Escape);Tap(214,EKeys::Down);Tap(217,EKeys::Enter);Picture(221,TEXT("Quit"));
Tap(224,EKeys::Enter);Tap(227,EKeys::Down);Tap(230,EKeys::Enter);
if(Frame==246)
{
    Check(!Front.Open() && !MenuPointer && !Front.Title && Front.Book[Book::Played],TEXT("start"));
    Check(!Blocked(GetActorLocation()),TEXT("safe spawn"));
}
Picture(257,TEXT("Arrival"));Tap(261,EKeys::Escape);
if(Frame==264) {PausedHour=Life->Clock.Hour;BeforePause=StormTime;}
Picture(274,TEXT("Pause"));
if(Frame==278) Check(Front.Page==PageType::Main && Life->Clock.Hour==PausedHour && StormTime==BeforePause,TEXT("paused"));
Tap(279,EKeys::Down);Tap(282,EKeys::Enter);Tap(285,EKeys::Up);Tap(288,EKeys::Up);
Tap(291,EKeys::Right);Tap(294,EKeys::Enter);
if(Frame==297) Check(Garage && Front.LaunchRace,TEXT("race garage"));
Picture(308,TEXT("RaceCar"));
Tap(311,EKeys::Enter);
if(Frame==325) Check(Driven>=0 && Circuit==Front.Track,TEXT("start circuit"));
Picture(331,TEXT("Race"));
Tap(334,EKeys::F10);Tap(338,EKeys::F10);Tap(341,EKeys::Home);
Tap(346,EKeys::Escape);Tap(349,EKeys::Down);Tap(352,EKeys::Enter);Tap(355,EKeys::Up);Tap(358,EKeys::Enter);
if(Frame==370) Check(WillowGame.Game.Active(),TEXT("pitch"));
Tap(373,EKeys::Escape);Tap(377,EKeys::Escape);Tap(380,EKeys::Down);Tap(383,EKeys::Enter);
Tap(386,EKeys::Down);Tap(389,EKeys::Down);Tap(392,EKeys::Enter);
if(Frame==400)
{
    Check(!FreeRoam && !Front.Open(),TEXT("field mission"));
    Mission.RecordGauge(0,720.f,12.f,10.f);
    SyncMissionVisuals();
}
Tap(403,EKeys::R);
Picture(411,TEXT("Restart"));
Tap(413,EKeys::Enter);
if(Frame==417) Check(Mission.GaugeMask==1 && !Front.Open(),TEXT("keep progress"));
Tap(419,EKeys::R);Tap(422,EKeys::Right);Tap(425,EKeys::Enter);
if(Frame==429) Check(!Mission.GaugeMask && !Front.Open(),TEXT("confirmed reset"));
Tap(431,EKeys::J);Tap(434,EKeys::M);Tap(437,EKeys::Five);
if(Frame==450)
{
    SaveProgress(0.f,true);
    Check(Districts::Zone(GetActorLocation())==4 && !Front.Problem(),TEXT("district"));
    for(int K=0;K<CityBook::Count;K++) Stamp(CityBook::Page(K));
    Mission.RecordGauge(0,720.f,12.125f,10.75f);
    Mission.CollectFuse();
    SaveProgress(0.f,true);
    auto Remember=GetActorLocation();
    Front=FCityFront{};
    Mission.Reset();
    ResetWalk();
    PrepareFront();
    Check(Front.Book.Complete() && Front.Paints()==7 && Front.Preferences[Opt::Volume]==7 &&
        Mission.GaugeMask==1 && Mission.FuseInInventory && Mission.Readings[0].RaisedMm==12.125f,TEXT("load player data"));
    LeaveFront();
    Check(FVector::Dist2D(Remember,GetActorLocation())<2.,TEXT("resume spot"));
}
Tap(464,EKeys::B);Tap(467,EKeys::Left);
Picture(474,TEXT("Unlock"));
Tap(477,EKeys::Escape);Tap(481,EKeys::Escape);Tap(484,EKeys::P);Tap(488,EKeys::Enter);
if(Frame==501)
{
    TArray<FString> Cards;
    IFileManager::Get().FindFiles(Cards,*(Photo.Directory/TEXT("City-Pass-*.png")),true,false);
    Check(Cards.Num()==2 && !Front.Problem(),TEXT("pass export"));
    LeaveFront();
}
// Drive the same guide code as a new player. Validate the arrival against
// the actual entrance/stop checks and the actual parked vehicle pool.
if(Frame>=502 && Frame<507)
{
    const int TrackId=Frame-502;
    ResetWalk();
    OpenFront(PageType::Guide);
    Front.Activity=CityBook::Tracks;
    Front.Track=TrackId;
    StartActivity();
    Check(Garage && Front.LaunchRace,TEXT("district garage"));
    if(Garage) CallVehicle();
    Check(Driven>=0 && Circuit==TrackId,TEXT("district route"));
}
if(Frame>=507 && Frame<517)
{
    ResetWalk();
    OpenFront(PageType::Guide);
    Front.Activity=CityBook::Lines;
    Front.Line=Frame-507;
    StartActivity();
    int Service=-1;
    const int Stop=NearbyService(Service);
    Check(Stop==Front.Line%Roads::HubCount && Service==Front.Line/Roads::HubCount,TEXT("boardable arrival"));
}
if(Frame>=517 && Frame<521)
{
    const int Face=Frame-517;
    Check(VisitShop(Face) && FrameShop()==Face,TEXT("photo at matching sign"));
}
if(Frame==521)
{
    ResetWalk();
    OpenFront(PageType::Guide);
    Front.Activity=CityBook::Edition;
    StartActivity();
    Check(Showing(),TEXT("gallery opened"));
}
if(Frame==522)
{
    OpenFront(PageType::Guide);
    Front.Activity=CityBook::Parcels;
    StartActivity();
    Check(CityMap && Shops.Directory && Shops.Ready[Shops.Selected],TEXT("shop guide"));
    Check(MeetShop(Shops.Selected) && ShopNear()==Shops.Selected,TEXT("talk at shop entrance"));
    ResetWalk();
    Life->Clock.Hour=1.5;
    OpenFront(PageType::Guide);
    Front.Activity=CityBook::Parcels;
}
Tap(524,EKeys::Enter);
if(Frame==527)
    Check(Shops.Directory && Life->Clock.Hour<2. && CanWaitForShop(Shops.Selected),TEXT("closed shop leaves clock alone"));
Tap(530,EKeys::W);
if(Frame==533)
    Check(Shops.Directory && ShopOpen(Shops.Selected) && Life->Clock.Hour>=5. && Life->Clock.Hour<5.1,TEXT("optional wait for next opening"));
Tap(535,EKeys::SpaceBar);
if(Frame==540)
{
    Check(!CityMap && ShopNear()==Shops.Selected,TEXT("travel after waiting"));
    SaveProgress(0.f,true);
    Check(!Front.Problem(),TEXT("checkpoints committed"));
    UE_LOG(LogTemp,Display,TEXT("LUCID FRONT %s %s"),OK?TEXT("PASS"):TEXT("FAIL"),*Photo.Directory);
    PC->ConsoleCommand(TEXT("quit"));return;
}
