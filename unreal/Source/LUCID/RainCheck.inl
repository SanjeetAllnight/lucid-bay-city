// Reproducible third-person evening rain. Measure after streaming and
// temporal history have settled. Capture frames outside the timing window.
constexpr int Span=210;
const int View=Frame/Span, Local=Frame%Span;
static const bool InspectVisibility=FParse::Param(FCommandLine::Get(),TEXT("VisibilityCheck"));
static const bool Services=FParse::Param(FCommandLine::Get(),TEXT("ServiceCheck"));
if(InspectVisibility && Frame==0) PC->ConsoleCommand(TEXT("stat initviews"));
if(View>=(Services?4:2)){ PC->ConsoleCommand(TEXT("quit")); return; }
if(Local==0)
{
    SandboxActive=true;
    Life->Clock.Hour=18.;
    WeatherMode=1;
    Rain=1;
    FVector P=View?Bay::Start:Court::Green()+FVector(-2890,1900,0);
    P.Z=ActiveGround(P);
    SetActorLocation(P);
    PC->SetControlRotation(FRotator(0,View?0:-139,0));
    if(View==2)
    {
        // One full-detail head and outfit, with normal street activity.
        if(MeetShop(0)) TalkShop(0);
    }
    if(View==3)
    {
        Shops.Chat=-1;
        P=FVector(PrintArcade::North-1760.,PrintArcade::East,0);
        P.Z=ActiveGround(P);
        SetActorLocation(P);
        PC->SetControlRotation(FRotator(0,0,0));
    }
    CameraDistance=0;
    Timings.Reset();
}
const double Now=FPlatformTime::Seconds();
if(Local>65 && Local<=195) Timings.Add((Now-Previous)*1000.);
Previous=Now;
Weather(Dt);
if(Services)
{
    Shops.Gesture=FMath::Max(0.f,Shops.Gesture-Dt);
    UpdateHours();
    FinishPhoto();
    RefreshGallery();
}
Life->Tick(Dt);
Pedestrians->Tick(Dt,Rain,GetActorLocation());
UpdateMissionAmbient(Dt);
Motion->Tick(Dt,Rain);
UpdateAvatar(Dt);
if(Local==196)
{
    if(Services) Pedestrians->Report();
    double Total=0;
    int Slow=0;
    for(double Ms:Timings) { Total+=Ms; Slow+=Ms>1000./30.; }
    Timings.Sort();
    UE_LOG(LogTemp,Display,TEXT("LUCID RAIN view=%d size=%dx%d scale=%.1f fps=%.2f p95=%.2f over33=%d/%d"),
        View,Size.X,Size.Y,IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))->GetFloat(),
        Timings.Num()*1000./Total,Timings[Timings.Num()*95/100],Slow,Timings.Num());
    if(InspectVisibility)
    {
        TInlineComponentArray<UPrimitiveComponent*> Primitives(this);
        const double Time=GetWorld()->GetTimeSeconds();
        int TotalCells=0,Recent=0;
        for(auto* Cell:Primitives)
        {
            if(!Cell->ComponentHasTag(TEXT("CityCell"))) continue;
            ++TotalCells;
            Recent+=Time-Cell->GetLastRenderTimeOnScreen()<.2;
        }
        auto Flag=[](const TCHAR* Name)
        {
            auto* C=IConsoleManager::Get().FindConsoleVariable(Name);
            return C?C->GetInt():-1;
        };
        UE_LOG(LogTemp,Display,TEXT("LUCID VISIBILITY view=%d frustum=%d occlusion=%d hzb=%d recent_cells=%d/%d"),
            View,Flag(TEXT("r.Visibility.FrustumCull.Enabled")),Flag(TEXT("r.AllowOcclusionQueries")),
            Flag(TEXT("r.HZBOcclusion")),Recent,TotalCells);
    }
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("RainCheck%d.png"),View),true,false);
}
++Frame;
return;
