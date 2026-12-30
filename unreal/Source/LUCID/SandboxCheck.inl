// Optional short integration check through the live Unreal input stack.
// Pause the scripted inputs while a variable-length route or animation
// owns the pawn. Key-up still needs to be delivered during the transition.
static int ActiveFrames=0;
if(Seat.Active())
{
    ++ActiveFrames;
    if(ActiveFrames==1)
        PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
            FInputDeviceId::CreateFromInternalId(0),EKeys::E,IE_Released,FPlatformTime::Cycles64()));
    if(ActiveFrames>240) { UE_LOG(LogTemp,Error,TEXT("Seat timed out")); PC->ConsoleCommand(TEXT("quit")); return; }
    if(Seat.Posing() && ActiveFrames%6==0)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Seat%03d_%03d.png"),Frame,ActiveFrames),false,false);
    if(PivotTurn.Active() && ActiveFrames%4==0)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Pivot%03d.png"),ActiveFrames),false,false);
}
else
{
    ActiveFrames=0;
    ++Frame;
    auto KeyAt=[&](FKey Key,int From,int Until)
    {
        if(Frame!=From && Frame!=Until) return;
        PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
            FInputDeviceId::CreateFromInternalId(0),Key,Frame==From?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    KeyAt(EKeys::Tab,17,24);
    KeyAt(EKeys::W,35,57);
    KeyAt(EKeys::LeftShift,35,57);
    KeyAt(EKeys::D,35,57);
    KeyAt(EKeys::E,69,71);
    if(Frame==76 && Driven<0) UE_LOG(LogTemp,Error,TEXT("Parked taxi entry failed"));
    if(Frame==254 && Driven>=0) UE_LOG(LogTemp,Error,TEXT("Parked taxi exit failed"));
    KeyAt(EKeys::G,80,82);
    KeyAt(EKeys::W,86,201);
    KeyAt(EKeys::SpaceBar,201,244);
    KeyAt(EKeys::E,248,251);
    KeyAt(EKeys::V,263,265);
    KeyAt(EKeys::M,271,273);
    KeyAt(EKeys::Down,273,274);
    KeyAt(EKeys::Four,277,279);
    KeyAt(EKeys::B,284,286);
    KeyAt(EKeys::Down,286,287);
    KeyAt(EKeys::Down,289,290);
    KeyAt(EKeys::Down,292,293);
    KeyAt(EKeys::Right,296,298);
    KeyAt(EKeys::Enter,310,312);
    KeyAt(EKeys::G,320,322);
    KeyAt(EKeys::W,325,377);
    KeyAt(EKeys::LeftShift,355,377);
    KeyAt(EKeys::A,335,341);
    KeyAt(EKeys::D,342,348);
    KeyAt(EKeys::R,390,392);
    if(Frame==225 && Life) Life->Clock.Hour=23.5;
    if(Frame==18 || Frame==275 || Frame==305 || Frame==317 || Frame==370)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Sandbox%03d.png"),Frame),false,false);
    if(Frame==30 || Frame==66 || Frame==102 || Frame==192 || Frame==260)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Sandbox%03d.png"),Frame),false,false);
    // Exercise the same screen-space hit regions used by pointer input.
    if(Frame==275 || Frame==305)
    {
        auto* HUD=Cast<ASurveyHUD>(PC->GetHUD());
        int Wide=0,High=0;
        PC->GetViewportSize(Wide,High);
        float Scale=FMath::Min(Wide/1440.f,High/810.f);
        if(HUD)
        {
            auto At=[&](float X,float Y){ return HUD->Pick(Wide*.5f+X*Scale,High*.5f+Y*Scale); };
            bool Good=Frame==275?
                (At(-430,-80).Action==EMenuPick::District && At(-430,-80).Index==1 &&
                 At(-495,-80).Action==EMenuPick::Number && At(-336,202).Action==EMenuPick::Accept):
                (At(-304,105).Action==EMenuPick::Model && At(15,130).Action==EMenuPick::Paint &&
                 At(187,184).Action==EMenuPick::Accept);
            UE_LOG(LogTemp,Display,TEXT("SANDBOX %s hit regions %s"),Frame==275?TEXT("map"):TEXT("garage"),Good?TEXT("PASS"):TEXT("FAIL"));
        }
    }
    if(Frame%15==0)
        UE_LOG(LogTemp,Display,TEXT("SANDBOX frame=%d near=%d seat=%d x=%.1f y=%.1f v=%.1f gate=%d view=%d"),
            Frame,NearbyCar,Driven,GetActorLocation().X,GetActorLocation().Y,Speed,Gate,int(ThirdPerson));
    KeyAt(EKeys::J,399,401);
    KeyAt(EKeys::Tab,439,441);
    if(Frame==430 || Frame==444)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Sandbox%03d.png"),Frame),false,false);
    if(Frame>=448) { PC->ConsoleCommand(TEXT("quit")); return; }
}
