const int K=F.Activity;
const float L=Mid-522,T=CY-339,R=L+1044;
const float Detail=L+397,Span=617;
const auto Tint=Hues[K];
Dialog(L,T,1044,678);
Heading(L,T,1044,TEXT("City guide"));
EndText(TEXT("Free roam   /   Pick an activity at any time"),R-97,T+33,18,Muted);
for(int I=0;I<CityBook::Count;I++)
{
    const bool On=K==I;
    const float Y=T+103+I*65;
    const bool Over=Hit(L+22,Y,345,58,PickKind::Activity,I);
    if(On || Over) Round(L+22,Y,345,58,10,On?Chosen:Hover);
    Icon(I,L+52,Y+29,24,On?Hues[I]:Muted);
    Text(F.ActivityName(I),L+80,Y+18,22,On?Cream:White,false,On);
    if(Book.Stamped(CityBook::Page(I)))
    {
        Dot(L+335,Y+29,10,PassTint);
        Stroke(L+330,Y+29,L+334,Y+33,1.8,Ink);
        Stroke(L+334,Y+33,L+340,Y+25,1.8,Ink);
    }
    else if(On || Over) Chev(L+335,Y+29,1,6,Mint);
}
Rect(L+32,T+574,323,1,Rule);
const bool More=Hit(L+22,T+589,345,64,PickKind::Passport);
Round(L+22,T+589,345,64,10,More?Chosen:Well);
Keycap(TEXT("P"),L+40,T+609,More);
Text(TEXT("City pass"),L+79,T+611,19,PassTint,false,true);
EndText(FString::Printf(TEXT("%d / 7 stamps"),Total),L+344,T+611,18,White);
Rect(L+381,T+106,1,544,Rule);

// Gallery art is pre-captured from the real level. Decode only the selected
// page and release its transient texture when the guide closes.
if(CoverIndex!=K)
{
    CoverIndex=K;
    const FString Path=FPaths::ProjectContentDir()/FString::Printf(TEXT("Survey/Guide/%d.jpg"),K);
    CoverPhoto=FImageUtils::ImportFileAsTexture2D(Path);
}
const float PictureHeight=231;
if(CoverPhoto)
{
    const float Portion=FMath::Min(1.f,PictureHeight/Span*(float(CoverPhoto->GetSizeX())/CoverPhoto->GetSizeY()));
    DrawTexture(CoverPhoto,Detail*S,(T+104)*S,Span*S,PictureHeight*S,0,(1.f-Portion)*.5f,1,Portion,White);
}
else
{
    Rect(Detail,T+104,Span,PictureHeight,Well);
    Icon(K,Detail+Span*.5f,T+218,90,Tint);
}
Rect(Detail,T+104+PictureHeight,Span,3,Tint);
const TCHAR* Labels[]={TEXT("PHOTO WALK"),TEXT("COURIER"),TEXT("CITY TRANSIT"),TEXT("FIVE KICKS"),
                       TEXT("TIME TRIAL"),TEXT("FIELD MISSION"),TEXT("PRINT GALLERY")};
const TCHAR* Areas[]={TEXT("East Market"),TEXT("All districts"),TEXT("All districts"),TEXT("West End"),
                      TEXT("All districts"),TEXT("East Market"),TEXT("East Market")};
Text(Labels[K],Detail,T+359,17,Tint,false,true);
EndText(Areas[K],R-30,T+359,18,Muted);
Text(F.ActivityName(K),Detail,T+390,31,Cream,false,true);
FString Intro,Tracker,Action,Option;
switch(K)
{
case CityBook::Prints:
    Intro=TEXT("Photograph four shop signs around one block. Keep the full sign inside the frame and click when the guides turn green. G opens your contact sheet.");
    Tracker=FString::Printf(TEXT("%d of 4 signs photographed"),W->Photo.Collected());
    Action=W->Photo.Collected()==4?TEXT("Revisit CHROMA"):TEXT("Visit next sign");
    break;
case CityBook::Parcels:
    if(W->Shops.Book.Parcel>=0)
    {
        const int To=W->Shops.Book.Target();
        Intro=FString::Printf(TEXT("Take the parcel to %s at %d %s. Follow the gold arrow. Press E at the door, then Enter to hand it over or use the night drop."),
            Local::Stores[To].Name,Local::Doors[To].Number(),Local::Stores[To].Shop);
        Action=TEXT("Track delivery");
    }
    else
    {
        const double Now=F.Title?Book[BookKey::Minute]/60.:W->Life->Clock.Hour;
        const int PickUp=W->Shops.Book.Pickup(Now,W->Shops.Ready);
        if(PickUp>=0 && !Local::Doors[PickUp].Open(Now))
            Intro=FString::Printf(TEXT("Pickups are closed. %s opens at %02d:00. In the shop list, press W to wait until opening, then Space to visit. Press E to talk and Enter to collect."),
                Local::Stores[PickUp].Shop,Local::Doors[PickUp].Opens);
        else
            Intro=TEXT("Deliver a parcel for a shop. Press Space to visit an open counter, E to talk and Enter to collect. The gold arrow leads to the other door.");
        Action=TEXT("Find a shop");
    }
    Tracker=FString::Printf(TEXT("%d of %d requests delivered"),Local::Log::Total(W->Shops.Book.Done),Local::Count);
    break;
case CityBook::Lines:
{
    const int Route=F.Line%Roads::HubCount;
    const TCHAR* Service=F.Line<Roads::HubCount?Districts::BusLines[Route]:TEXT("Taxi");
    Option=FString::Printf(TEXT("%s    /    %s  to  %s"),Service,Districts::Stops[Route],Districts::Stops[Roads::Opposite(Route)]);
    Tracker=FString::Printf(TEXT("%d of 10 routes ridden"),Local::Log::Total(Book[BookKey::Rides]));
    Intro=TEXT("Take a full trip. Press E at the stop to board and Space to speed up. V switches to the passenger view.");
    Action=TEXT("Visit stop");
    break;
}
case CityBook::Goals:
    Intro=TEXT("Score at least once in five kicks. Aim with the mouse. Hold Space and release in the green zone. Gold rings are worth three points and move from 17:00 to 22:00.");
    Tracker=FString::Printf(TEXT("Best    Day  %d / 15     Floodlights  %d / 15"),W->WillowGame.Best[0],W->WillowGame.Best[1]);
    Action=TEXT("Play five kicks");
    break;
case CityBook::Tracks:
{
    const int Track=F.Track;
    Option=FString::Printf(TEXT("%s    /    %s    ·    %d m"),Districts::Names[Track],Courses[Track],Distances[Track]);
    Intro=TEXT("Pick a car, then cross the start and follow the gold checkpoints. Return through the start to set your time. G cancels the run.");
    Tracker=Book.Best(Track)?FString::Printf(TEXT("Best    %.2f s"),Book.Best(Track)*.001):FString(TEXT("No time recorded"));
    Action=TEXT("Choose a car");
    break;
}
case CityBook::Dispatch:
    Intro=W->Mission.CanOpenReport()?TEXT("Review the readings and the midnight transmission. Send your recommendation to dispatch. Use J to go back to free roam."):
        TEXT("The gauges have gone silent. Log all three, repair the relay and decide where to send a patrol. Hold E at each gauge. Tab opens your notes. J returns to free roam.");
    Tracker=UTF8_TO_TCHAR(SignalLost::StageName(W->Mission.CurrentStage));
    Action=W->Mission.CanOpenReport()?TEXT("View report"):W->Mission.GaugeMask?TEXT("Resume mission"):TEXT("Start mission");
    break;
case CityBook::Edition:
    Intro=TEXT("The gallery opens its evening show from 18:00 to 22:00. Fill all four frames, press E beside a photo and save your poster with Enter. Empty frames lead to missing shots.");
    Tracker=FString::Printf(TEXT("%d of 4 prints ready"),W->Photo.Collected());
    Action=(F.Title?PrintArcade::Showing(Book[BookKey::Minute]/60.):W->Showing())?TEXT("Visit gallery"):TEXT("Visit at 18:30");
    break;
}
Paragraph(Intro,Detail,T+439,Span-6,20,White);
if(!Option.IsEmpty())
{
    Nudge(Detail,T+527,-1,0);Nudge(R-68,T+527,1,0);
    Text(Option,Detail+Span*.5f,T+537,18,Cream,true,true);
}
Rect(Detail,T+582,Span,1,Rule);
if(W->CanStartActivity())
{
    Text(Tracker,Detail,T+619,17,Muted);
    Button(R-243,T+602,213,Action,PickKind::Accept);
}
else
{
    Text(TEXT("Travel from the street on foot."),Detail,T+617,18,Muted);
    Button(R-243,T+602,213,TEXT("Back"),PickKind::Close);
}
