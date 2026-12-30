// Opt-in packaged input smoke test. Each run uses its own Saved subfolder.
++Frame;
auto Tap=[&](FKey Key,int When)
{
    if(Frame!=When && Frame!=When+1) return;
    PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
        FInputDeviceId::CreateFromInternalId(0),Key,Frame==When?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
};
static bool Valid=true;
const bool TourGallery=FParse::Param(FCommandLine::Get(),TEXT("GalleryReview"));
auto Expect=[&](bool Okay,const TCHAR* StepName)
{
    if(!Okay) UE_LOG(LogTemp,Error,TEXT("CHROMA check failed at %d %s (active=%d focus=%d prints=%d)"),
        Frame,StepName,int(Photo.Active),Photo.Framed,Photo.Collected());
    Valid &= Okay;
};
if(Frame==1)
{
    WeatherMode=1;
    if(Life) { Life->Clock.Paused=true; Life->Clock.Hour=17.5; }
}
Tap(EKeys::C,12);
Tap(EKeys::Enter,21);
if(Frame==25) Expect(Photo.Active && Photo.Collected()==0 && Photo.Framed<0,TEXT("free photo"));
Tap(EKeys::M,28);
if(Frame==34)
{
    Expect(CityMap && !Photo.Active,TEXT("map"));
    FScreenshotRequest::RequestScreenshot(Photo.Directory/TEXT("Map.png"),false,false);
}
Tap(EKeys::C,38);
Tap(EKeys::MouseScrollUp,61);
if(Frame==73)
{
    Expect(Photo.Active && Photo.Fov==52 && StormFrame==24,TEXT("lens control"));
    FScreenshotRequest::RequestScreenshot(Photo.Directory/TEXT("Finder.png"),false,false);
}
for(int I=0;I<Chroma::Count;++I)
{
    const int K=(Chroma::Lab+I)%4, Start=38+I*50;
    if(I>0 && Frame==Start)
    {
        Expect(VisitShop(K),TEXT("safe pavement"));
        if(Life) Life->Clock.Hour=17.5+I*.55;
    }
    if(Frame==Start+39)
    {
        Expect(Photo.Framed==K,TEXT("framing"));
        UE_LOG(LogTemp,Display,TEXT("CHROMA %s focus=%d at %.1f %.1f"),Chroma::Names[K],
            Photo.Framed,GetActorLocation().X,GetActorLocation().Y);
    }
    Tap(I==0?EKeys::LeftMouseButton:EKeys::Enter,Start+40);
    if(Frame==Start+46) Expect(Photo.Collected()==I+1,TEXT("print"));
}
Tap(EKeys::Enter,235); // retaking the diner must keep the original
Tap(EKeys::C,238);
Tap(EKeys::C,243);
if(Frame==247)
{
    TArray<FString> Shots;
    IFileManager::Get().FindFiles(Shots,*(Photo.Directory/TEXT("East-Market-*.png")),true,false);
    Expect(Photo.Active && Photo.Collected()==4 && Shots.Num()==5,TEXT("reopen and retake"));
}
Tap(EKeys::G,250);
if(Frame==309)
{
    Expect(Photo.Sheet && Prints[0] && Prints[1] && Prints[2] && Prints[3],TEXT("contact sheet"));
    FScreenshotRequest::RequestScreenshot(Photo.Directory/TEXT("Sheet.png"),false,false);
}
Tap(EKeys::Escape,312);
Tap(EKeys::Escape,317);
if(Frame==322)
{
    Expect(!Photo.Active && !Photo.Sheet && !CityMap && ThirdPerson && !HideUI,TEXT("return to play"));
    UE_LOG(LogTemp,Display,TEXT("LUCID CHROMA %s %s"),Valid?TEXT("PASS"):TEXT("FAIL"),*Photo.Directory);
    if(!TourGallery && !FParse::Param(FCommandLine::Get(),TEXT("DoorReview")))
    {
        PC->ConsoleCommand(TEXT("quit"));
        return;
    }
}
// Optional continuation. Traverse the actual arcade with the movement keys,
// then open a print. Gallery checks never read or write the player's album.
if(Frame>322 && TourGallery)
{
    static int MostViewers=0;
    MostViewers=FMath::Max(MostViewers,Pedestrians->GalleryViewers());
    Tap(EKeys::M,324);
    Tap(EKeys::G,329);
    if(Frame==338) Expect(!CityMap && PrintArcade::Nearby(GetActorLocation().X,GetActorLocation().Y),TEXT("gallery entrance"));
    if(Frame==360) FScreenshotRequest::RequestScreenshot(TEXT("ShopsGalleryDoor.png"),false,false);
    if(Frame==365 || Frame==704)
        for(auto Key:{EKeys::W,EKeys::LeftShift}) PC->InputKey(FInputKeyEventArgs(
            GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
            Key,Frame==365?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    if(Frame==409)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("ShopsGalleryHall.png"),false,false);
        Expect(Mounted==15,TEXT("four framed photographs"));
    }
    if(Frame==515)
    {
        const FVector P=GetActorLocation();
        Expect(PrintArcade::Inside(P.X,P.Y) && Sheltered(P+FVector(0,0,160.)),TEXT("sheltered in gallery"));
        Expect(StaticBlocked(P+FVector(0,430,0)),TEXT("solid wall"));
        Expect(FlightBlocked(P+FVector(0,0,420)),TEXT("roof clearance"));
        FScreenshotRequest::RequestScreenshot(TEXT("ShopsGalleryWalk.png"),false,false);
    }
    if(Frame==716)
    {
        Expect(GetActorLocation().X>PrintArcade::North+PrintArcade::End && !Blocked(GetActorLocation()),TEXT("cross the block"));
        for(int K=0;K<4;++K)
        {
            FVector P(PrintArcade::North+PrintArcade::Station(K),PrintArcade::East-PrintArcade::Wall(K)*73.,0.);
            P.Z=ActiveGround(P);
            SetActorLocation(P);
            Expect(!StaticBlocked(P) && ClosestPrint()==K,TEXT("walk up to print"));
        }
        ThirdPerson=false;
        Controller->SetControlRotation(FRotator(-1,90,0));
        Life->Clock.Hour=20.;
    }
    if(Frame==751) FScreenshotRequest::RequestScreenshot(TEXT("ShopsGalleryPrint.png"),false,false);
    Tap(EKeys::E,753);
    if(Frame==761)
    {
        UE_LOG(LogTemp,Display,TEXT("LUCID evening visitors at prints=%d"),MostViewers);
        Expect(MostViewers>0,TEXT("gallery visitors in rain"));
        Expect(Photo.Sheet && Photo.Collected()==4,TEXT("view a print in gallery"));
        Expect(Photo.EditionTime==1200,TEXT("night edition proof"));
        FScreenshotRequest::RequestScreenshot(TEXT("ShopsEditionProof.png"),false,false);
    }
    Tap(EKeys::Enter,763);
    if(Frame==766)
    {
        TArray<FString> Cards;
        IFileManager::Get().FindFiles(Cards,*(Photo.Directory/TEXT("Night-Edition-*.png")),true,false);
        Expect(Cards.Num()==1 && Photo.PendingFile.IsEmpty(),TEXT("exhibition PNG"));
        ResetWalk();
    }
    if(Frame==768)
    {
        Expect(Mounted==0 && !Prints[0],TEXT("gallery releases previews"));
        // Check empty-frame navigation independently of the print display.
        Photo.Directory=Photo.Directory/TEXT("Fresh");
        Expect(VisitGallery(),TEXT("gallery revisit"));
        FVector P(PrintArcade::North+PrintArcade::Station(2),PrintArcade::East,0);
        P.Z=ActiveGround(P);
        SetActorLocation(P);
        ThirdPerson=false;
        Controller->SetControlRotation(FRotator(-1,-90,0));
    }
    if(Frame==793) FScreenshotRequest::RequestScreenshot(TEXT("ShopsGalleryEmpty.png"),false,false);
    Tap(EKeys::E,795);
    if(Frame==803)
    {
        Expect(Photo.Active && Photo.Framed==Chroma::Lab && Photo.Collected()==0,TEXT("empty frame points to camera"));
        UE_LOG(LogTemp,Display,TEXT("LUCID GALLERY %s"),Valid?TEXT("PASS"):TEXT("FAIL"));
        PC->ConsoleCommand(TEXT("quit"));return;
    }
}
// Optional eye-level oblique views to check the reveal and threshold.
else if(Frame>322)
{
    const int Face=(Frame-323)/42, Step=(Frame-323)%42;
    if(Face>=Chroma::Count)
    {
        PC->ConsoleCommand(TEXT("quit"));
        return;
    }
    if(Step==0)
    {
        ThirdPerson=false;
        HideUI=true;
        const FVector Along=Chroma::Normal((Face+1)%4)*(Face==Chroma::Lab?-212.:212.);
        FVector P=Chroma::Sign(Face)+Chroma::Normal(Face)*125+Along;
        P.Z=ActiveGround(P);
        SetActorLocation(P);
        Controller->SetControlRotation((-Chroma::Normal(Face)*360-Along-FVector::UpVector*34).Rotation());
        if(Life) Life->Clock.Hour=18.85;
    }
    if(Step==38) FScreenshotRequest::RequestScreenshot(Photo.Directory/FString::Printf(TEXT("Door-%d.png"),Face),false,false);
}
