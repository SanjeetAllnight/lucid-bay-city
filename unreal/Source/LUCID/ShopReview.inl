// Isolated save. Exercise the directory, shop prompts and an after-hours
// delivery through the controller. Inspect every actual doorway on the map.
++Frame;
static bool Pass=true;
auto Expect=[&](bool Good,const TCHAR* What){
    if(!Good) UE_LOG(LogTemp,Error,TEXT("LUCID SHOPS failed %s frame=%d"),What,Frame);
    Pass &= Good;
};
auto Tap=[&](FKey Key,int When){
    if(Frame!=When && Frame!=When+1) return;
    PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
        FInputDeviceId::CreateFromInternalId(0),Key,Frame==When?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
};
auto Snap=[&](int At,const TCHAR* Name){
    if(Frame==At) FScreenshotRequest::RequestScreenshot(Name,false,false);
};
if(Frame==1)
{
    Life->Clock.Paused=true;Life->Clock.Hour=17.4;
    WeatherMode=2;
    for(int Id=0;Id<Local::Count;++Id)
    {
        bool Clear=Shops.Ready[Id] && MeetShop(Id) && ShopNear()==Id;
        UE_LOG(LogTemp,Display,TEXT("LUCID counter %d %s access=%d"),Id,Local::Stores[Id].Shop,int(Clear));
        Expect(Clear,TEXT("shop approach"));
    }
    ResetWalk();
}
Tap(EKeys::M,9);Tap(EKeys::D,13);
Snap(20,TEXT("ShopsDirectory.png"));
Tap(EKeys::SpaceBar,23);
if(Frame==29) Expect(!CityMap && ShopNear()==0,TEXT("visit photo lab"));
Snap(48,TEXT("ShopsFront.png"));
Tap(EKeys::E,49);
if(Frame==56) Expect(Shops.Chat==0,TEXT("talk"));
Snap(79,TEXT("ShopsOffer.png"));
Tap(EKeys::Enter,81);
if(Frame==84) Expect(Shops.Book.Parcel==0,TEXT("collection"));
Snap(105,TEXT("ShopsGuide.png"));
Tap(EKeys::M,111); Tap(EKeys::D,114);
Snap(120,TEXT("ShopsBag.png"));
Tap(EKeys::Escape,122); Tap(EKeys::Escape,125);
if(Frame==128)
{
    ResetMission();
    FShopRounds Reload;
    Reload.File=Shops.File;
    Reload.Load();
    Expect(Reload.Book.Parcel==0 && Shops.Book.Target()==1 && Reload.Book.Known(0),TEXT("save, reload and reset"));
    Life->Clock.Hour=1.25;
    Expect(MeetShop(1),TEXT("drop off"));
}
Tap(EKeys::E,155);Snap(180,TEXT("ShopsNight.png"));Tap(EKeys::Enter,182);Tap(EKeys::Enter,187);
if(Frame==192)
{
    Expect(Shops.Book.Parcel==-1 && Shops.Book.Delivered(0) && !Shops.Book.Known(1),TEXT("night drop"));
    Life->Clock.Hour=11.9;
}
Tap(EKeys::E,211);
Snap(238,TEXT("ShopsReturn.png"));
Tap(EKeys::Enter,241);
if(Frame==246)
{
    Expect(Shops.Book.Target()==0,TEXT("return accepted"));
    Expect(MeetShop(0),TEXT("return to photo lab"));
}
Tap(EKeys::E,269);Tap(EKeys::Enter,275);
Snap(289,TEXT("ShopsThanks.png"));
Tap(EKeys::Enter,297);
if(Frame==300)
{
    FShopRounds Reload;
    Reload.File=Shops.File;
    Reload.Load();
    Expect(Reload.Book.Done==3 && Reload.Book.Parcel==-1,TEXT("both delivery stamps"));
}
const bool Portraits=FParse::Param(FCommandLine::Get(),TEXT("ResidentReview"));
if(Frame>=300 && Portraits && Frame<300+Local::Count*29)
{
    const int K=(Frame-300)/29;
    const int StepId=(Frame-300)%29;
    if(StepId==0)
    {
        Shops.Chat=-1;
        Life->Clock.Hour=15.5;
        Expect(MeetShop(K),TEXT("resident view"));
        TalkShop(K);
    }
    if(StepId==26) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("ShopsPerson%02d.png"),K),false,false);
}
if(Frame==(Portraits?300+Local::Count*29:300))
{
    UE_LOG(LogTemp,Display,TEXT("LUCID SHOPS %s"),Pass?TEXT("PASS"):TEXT("FAIL"));
    PC->ConsoleCommand(TEXT("quit"));return;
}
