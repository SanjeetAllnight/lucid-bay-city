const float L=Mid-427,T=CY-326,R=L+854;
Dialog(L,T,854,652);
if(F.Page==ViewPage::Controls)
{
    Heading(L,T,854,TEXT("Controls"));
    const TCHAR* Tabs[]={TEXT("On foot"),TEXT("Driving"),TEXT("Travel"),TEXT("Activities"),TEXT("City")};
    for(int I=0;I<5;I++)
    {
        const float X=L+31+I*160;
        const bool Hot=Hit(X,T+101,151,43,PickKind::Topic,I);
        const bool On=F.Topic==I;
        Round(X,T+101,151,43,9,On?Mint:Hot?Hover:Well);
        Text(Tabs[I],X+75.5,T+113,19,On?Ink:White,true,true);
    }
    struct FEntry {const TCHAR* Key; const TCHAR* Label;};
    static const FEntry Rows[5][9]={
        {{TEXT("WASD"),TEXT("Walk in the direction you’re looking")},
         {TEXT("Mouse"),TEXT("Look around")},
         {TEXT("Shift  /  Space"),TEXT("Sprint  /  Jump")},
         {TEXT("E"),TEXT("Talk, interact or enter a parked vehicle")},
         {TEXT("V"),TEXT("Switch between first and third person")},
         {TEXT("Ctrl + wheel"),TEXT("Change follow distance. Ctrl + middle click resets it.")},
         {TEXT("C"),TEXT("Use the camera. Click to shoot, scroll to zoom.")},
         {TEXT("B"),TEXT("Choose a vehicle, then press Enter to drive")},
         {TEXT("Tab"),TEXT("Hold for contextual controls")}},
        {{TEXT("W  /  S"),TEXT("Accelerate  /  Brake, then reverse")},
         {TEXT("A  /  D"),TEXT("Steer")},
         {TEXT("Space"),TEXT("Handbrake")},
         {TEXT("Shift + W"),TEXT("Boost. Close passes recharge the meter.")},
         {TEXT("Mouse  /  C"),TEXT("Orbit  /  Look behind")},
         {TEXT("G"),TEXT("Start or cancel a district circuit")},
         {TEXT("M"),TEXT("Open the map while stopped")},
         {TEXT("E"),TEXT("Exit at a clear door when stopped")},
         {TEXT("Home"),TEXT("Leave the car and return to Canal Avenue")}},
        {{TEXT("M"),TEXT("Open the map. Use 1–5 to travel on foot.")},
         {TEXT("Up  /  Down"),TEXT("Choose a district on the map")},
         {TEXT("Left  /  Right"),TEXT("Select bus, taxi or parking")},
         {TEXT("Tab  /  Space"),TEXT("Swap stops  /  Travel to the waiting area")},
         {TEXT("Enter"),TEXT("Pin a route. Backspace clears it.")},
         {TEXT("E"),TEXT("Wait and board. Press again to leave at a safe curb.")},
         {TEXT("Space  /  V"),TEXT("Speed up a ride  /  Change passenger view")},
         {TEXT("F"),TEXT("Launch or land your drone")},
         {TEXT("Space  /  C"),TEXT("Fly higher  /  Descend")}},
        {{TEXT("M then C"),TEXT("Visit CHROMA. Photograph four signs around the block.")},
         {TEXT("G"),TEXT("See your prints while using the camera")},
         {TEXT("M then G"),TEXT("Enter the Print Gallery. Collect a poster after 18:00.")},
         {TEXT("M then D"),TEXT("Choose a delivery. Space visits a shop.")},
         {TEXT("M then W"),TEXT("Travel to Willow Five. Press E at the ball.")},
         {TEXT("Mouse  /  Space"),TEXT("Aim a kick  /  Hold and release in the green zone")},
         {TEXT("J"),TEXT("Switch between Signal Lost and free roam on foot")},
         {TEXT("Hold E"),TEXT("Log a gauge. Press E once at a cabinet.")},
         {TEXT("Tab  /  G"),TEXT("In Signal Lost, open field notes or compare flood depths.")}},
        {{TEXT("Esc"),TEXT("Close the current activity or open the pause menu")},
         {TEXT("F10"),TEXT("Pause or resume anywhere")},
         {TEXT("Home"),TEXT("Return to Canal Avenue with progress intact")},
         {TEXT("H  /  L"),TEXT("Hide the interface  /  Toggle flashlight on foot")},
         {TEXT("T"),TEXT("Cycle weather through auto, heavy rain, clear and drizzle")},
         {TEXT("K  /  Y"),TEXT("Pause city time  /  Change its speed")},
         {TEXT(",  /  ."),TEXT("Step back or forward by one hour")},
         {TEXT("P  /  Q"),TEXT("Play the flood recording  /  Change the road height")},
         {TEXT("Right mouse"),TEXT("Hold to scan the street. [ and ] seek the flood recording.")}}
    };
    for(int I=0;I<9;I++)
    {
        float Y=T+174+I*47;
        const auto& Entry=Rows[F.Topic][I];
        Keycap(Entry.Key,L+38,Y);
        Text(Entry.Label,L+230,Y+3,19,White);
    }
    Rect(L+32,T+600,790,1,Rule);
    Text(TEXT("Left / Right     Change page"),L+36,T+618,17,Muted);
    EndText(TEXT("Esc     Back"),R-36,T+618,17,Muted);
}
else if(F.Page==ViewPage::Options)
{
    Heading(L,T,854,TEXT("Settings"));
    const auto& Pref=F.Preferences;
    const TCHAR* Labels[]={TEXT("Graphics"),TEXT("Display"),TEXT("Frame limit"),TEXT("Vertical sync"),
        TEXT("Master volume"),TEXT("Mouse sensitivity"),TEXT("Invert vertical look"),TEXT("Reduced camera motion")};
    const TCHAR* Qualities[]={TEXT("Adaptive"),TEXT("Light"),TEXT("Quality")};
    const TCHAR* Help[]={TEXT("Adjusts detail and resolution to target at least 30 FPS."),
        TEXT("A lower rendering budget, fewer distant lights and no dynamic shadows."),
        TEXT("Full resolution with stronger reflections and shadows. Best on faster GPUs.")};
    const TCHAR* Windows[]={TEXT("Borderless"),TEXT("1280 × 720"),TEXT("1600 × 900"),TEXT("1920 × 1080")};
    const TCHAR* Tips[]={Help[Pref[PrefKey::Graphics]],TEXT("Choose a window size or fill the desktop."),
        TEXT("A lower limit can reduce heat and fan noise."),TEXT("Match the display refresh to reduce tearing."),
        TEXT("Applies to sounds across the city, including vehicles and mission cues."),
        TEXT("Adjusts the camera, driving view, photography, rides and kick aiming."),
        TEXT("Reverse the vertical direction of mouse movement."),
        TEXT("Removes head bob, boost zoom, title camera drift and automatic kick zoom.")};
    const int Cap=PrefKey::Caps[Pref[PrefKey::Limit]];
    const FString Values[]={Qualities[Pref[PrefKey::Graphics]],Windows[Pref[PrefKey::Screen]],
        Cap?FString::Printf(TEXT("%d FPS"),Cap):FString(TEXT("Unlimited")),Pref[PrefKey::Sync]?TEXT("On"):TEXT("Off"),
        FString::Printf(TEXT("%d%%"),10*Pref[PrefKey::Volume]),FString::Printf(TEXT("%.1f×"),.1*Pref[PrefKey::Look]),
        Pref[PrefKey::Invert]?TEXT("On"):TEXT("Off"),Pref[PrefKey::Steady]?TEXT("On"):TEXT("Off")};
    for(int I=0;I<PrefKey::Number;I++)
    {
        const float Y=T+98+I*52;
        bool Hot=Hit(L+24,Y,806,48,PickKind::Setting,I);
        if(Hot || F.Setting==I) Round(L+24,Y,806,48,9,F.Setting==I?Chosen:Hover);
        Text(Labels[I],L+43,Y+14,20,White,false,I==F.Setting);
        Nudge(R-310,Y+5,-1,I);
        Text(Values[I],R-193,Y+14,20,Mint,true,true);
        Nudge(R-74,Y+5,1,I);
    }
    Paragraph(Tips[F.Setting],L+36,T+534,777,18,Muted);
    Button(L+30,T+580,206,TEXT("Restore defaults"),PickKind::Defaults,-1,false);
    EndText(F.OptionsFailed?TEXT("Settings could not be saved"):TEXT("Saved automatically    ·    Esc to return"),
            R-33,T+595,18,F.OptionsFailed?Gold:Muted);
}
else
{
    Heading(L,T,854,TEXT("Credits"));
    Seal(L+58,T+140,26,Mint);
    Text(TEXT("LUCID    /    Bay City"),L+112,T+114,31,Cream,false,true);
#if PLATFORM_WINDOWS
    Text(TEXT("Windows    ·    1.0.1    ·    A game by LUCID contributors"),L+113,T+153,18,Muted);
#else
    Text(TEXT("Linux    ·    1.0.1    ·    A game by LUCID contributors"),L+113,T+153,18,Muted);
#endif
    const auto Row=[&](float Y,const TCHAR* Label,const TCHAR* Words)
    {
        Text(Label,L+34,T+Y,18,Mint,false,true);
        Paragraph(Words,L+244,T+Y,562,18,White);
    };
    Row(215,TEXT("Sky & materials"),TEXT("Poly Haven, Rob Tuytel and Matterfield"));
    Row(263,TEXT("Character base"),TEXT("MakeHuman community, Data Collection AB, Joel Palmius, Jonas Hauquier and Manuel Bastioni"));
    Row(332,TEXT("City & sound"),TEXT("Original streets, vehicles, characters and procedural audio made for LUCID."));
    Row(400,TEXT("Built with"),TEXT("Unreal Engine 5.9 and Blender"));
    Rect(L+34,T+451,786,1,Rule);
    Paragraph(TEXT("LUCID — Bay City uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere."),
        L+34,T+476,774,17,Muted);
    Text(TEXT("Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved."),
        L+34,T+533,17,Muted);
    Text(TEXT("See the Notices folder for additional credits and licenses."),L+34,T+601,17,White);
    EndText(TEXT("Esc     Back"),R-34,T+601,17,Muted);
}
