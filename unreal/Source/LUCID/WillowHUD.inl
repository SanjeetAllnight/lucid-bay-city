const auto& Pitch=W->WillowGame;
const auto& Play=Pitch.Game;
const auto& Shot=Play.Shot;
const int Best=Pitch.Best[int(Play.Lights)];
const FString Name=Play.Lights?TEXT("Floodlights"):TEXT("Open play");
const FLinearColor Amber(1.f,.57f,.085f),Miss(.94f,.30f,.20f);
auto Tint=[&](int Points){return Points==3?Amber:Points==1?Green:Miss;};
if(Play.Phase==Willow::Stage::End)
{
    const float X=Mid-251,Y=Height*.5f-180;
    Dialog(X,Y,502,360);
    Text(TEXT("WILLOW FIVE    /    WEST END"),X+28,Y+25,16,Green,false,true);
    EndText(Name,X+474,Y+24,17,Muted);
    Text(FString::Printf(TEXT("%d"),Play.Score),X+26,Y+56,67,White,false,true);
    const float ScoreW=Measure(FString::FromInt(Play.Score),67,true).X;
    Text(TEXT("/ 15"),X+38+ScoreW,Y+90,25,Muted);
    EndText(FString::Printf(TEXT("%d goals   ·   %d rings"),Play.Goals,Play.Bullseyes),X+474,Y+91,21,White,true);
    for(int K=0;K<Willow::Count;K++)
    {
        int P=Play.Record[K];
        float L=X+28+K*91;
        Round(L,Y+145,82,68,9,Well);
        Round(L+12,Y+145,58,3,1.5,Tint(P));
        Text(FString::Printf(TEXT("%d"),P),L+41,Y+155,24,Tint(P),true,true);
        Text(P==3?TEXT("Ring"):P==1?TEXT("Goal"):TEXT("Miss"),L+41,Y+187,15,Muted,true);
    }
    const FString Status=!Pitch.Saved?FString(TEXT("Could not save this score")):
        Pitch.NewBest?FString(TEXT("New personal best")):FString::Printf(TEXT("Personal best    %d / 15"),Best);
    Text(Status,X+28,Y+238,20,Pitch.Saved?Green:Gold,false,true);
    Rect(X+28,Y+282,446,1,Rule);
    HintKey(TEXT("Enter"),TEXT("Play again"),X+29,Y+306);
    HintKey(TEXT("Esc"),TEXT("Leave pitch"),X+331,Y+306);
    return;
}
Panel(28,28,269,105);
Text(TEXT("WILLOW FIVE"),46,44,17,Green,false,true);
EndText(Name,277,44,16,Muted);
Text(FString::Printf(TEXT("Kick %d of 5"),Play.Index+1),46,71,23,White,false,true);
EndText(FString::Printf(TEXT("%d pts"),Play.DisplayScore()),277,71,23,White,true);
for(int K=0;K<Willow::Count;K++)
{
    auto Color=K<Play.Index?Tint(Play.Record[K]):K==Play.Index?White:Rule;
    if(K==Play.Index && Shot.Behind) Color=Tint(Shot.Points());
    Round(46+47*K,110,42,6,3,Color);
}
Panel(Width-254,28,226,73);
Text(TEXT("Personal best"),Width-236,42,17,Muted);
EndText(FString::Printf(TEXT("%d / 15"),Best),Width-45,42,17,White,true);
Text(TEXT("Goal   +1"),Width-236,70,17,Green,false,true);
EndText(TEXT("Ring   +3"),Width-45,70,17,Amber,true);

auto Screen=[&](double U,double H)
{
    FVector2D P;
    PlayerOwner->ProjectWorldLocationToScreen(FWillowMatch::World({U,0.,H}),P);
    return P/S;
};
if(!Shot.Behind && (!Shot.PostHit || Shot.Age<.8))
{
    auto Target=Play.Target(Play.Time);
    auto RingAt=Screen(Target.U,Target.H);
    const double R=FVector2D::Distance(Screen(Target.U+Willow::Ring,Target.H),RingAt);
    Dot(RingAt.X,RingAt.Y,R,Fade(Amber,.14));
    for(int K=0;K<48;K++)
    {
        const double A=K*UE_DOUBLE_PI/24.,B=(K+1)*UE_DOUBLE_PI/24.;
        Stroke(RingAt.X+R*cos(A),RingAt.Y+R*sin(A),RingAt.X+R*cos(B),RingAt.Y+R*sin(B),3.f,Amber);
    }
    if(Play.Ready())
    {
        auto Point=Screen(Play.Aim.U,Play.Aim.H);
        float X=Point.X,Y=Point.Y;
        Dot(X,Y,5,Navy);Dot(X,Y,2.6,White);
        for(int Sign:{-1,1})
        {
            Stroke(X+Sign*7,Y,X+Sign*14,Y,3,Ink);
            Stroke(X,Y+Sign*7,X,Y+Sign*14,3,Ink);
            Stroke(X+Sign*7,Y,X+Sign*14,Y,1.6,White);
            Stroke(X,Y+Sign*7,X,Y+Sign*14,1.6,White);
        }
    }
}
if(Play.Ready())
{
    const float L=Mid-248,Y=Height-110;
    Panel(L,Y,496,82);
    Keycap(TEXT("Space"),L+15,Y+12,true);
    const bool Held=Play.Phase==Willow::Stage::Loading;
    Text(Held?TEXT("Release in the green zone"):TEXT("Hold to power up"),L+89,Y+15,19,White,false,true);
    EndText(Held?FString::Printf(TEXT("%d%%"),FMath::RoundToInt32(Play.Power*100.)):
        FString(TEXT("Aim for gold")),L+478,Y+16,18,Held?White:Amber,true);
    Round(L+19,Y+54,458,9,4,Rule);
    Round(L+19+458*.57f,Y+50,458*.16f,17,4,Green);
    Round(L+19,Y+56,458*Play.Power,5,2,White);
    Dot(L+19+458*Play.Power,Y+58.5,6,White);
    Panel(28,Y+25,356,57);
    float More=HintKey(TEXT("Mouse"),TEXT("Aim"),44,Y+41);
    More=HintKey(TEXT("V"),TEXT("View"),More,Y+41);
    HintKey(TEXT("Tab"),TEXT("Tips"),More,Y+41);
    Panel(Width-285,Y+25,257,57);
    More=HintKey(TEXT("R"),TEXT("Restart"),Width-269,Y+41);
    HintKey(TEXT("Esc"),TEXT("Leave"),More,Y+41);
}
else if(Shot.Behind || (Shot.PostHit && Shot.Age>.8))
{
    const FString Result=Shot.Hit?TEXT("On target     +3"):Shot.Goal?TEXT("Goal     +1"):
        Shot.PostHit?TEXT("Off the frame"):Shot.Over?TEXT("Over the bar"):TEXT("Wide");
    const float A=Measure(Result,26,true).X+52;
    Panel(Mid-A*.5f,Height-105,A,57);
    Text(Result,Mid,Height-90,26,Tint(Shot.Points()),true,true);
}
if(Play.Phase==Willow::Stage::Aim && PlayerOwner->IsInputKeyDown(EKeys::Tab))
{
    const float L=Mid-306,T=Height*.5f-146;
    Dialog(L,T,612,292);
    Text(TEXT("Willow Five"),L+26,T+24,30,White,false,true);
    EndText(Name,L+586,T+31,18,Green,true);
    Rect(L+26,T+72,560,1,Rule);
    Text(TEXT("Use the mouse, arrow keys or WASD to aim."),L+26,T+92,20,White);
    Text(TEXT("Hold Shift for finer key control. Middle-click resets aim."),L+26,T+122,18,Muted);
    Text(TEXT("Hold Space or left click. Release in the green zone."),L+26,T+162,20,White);
    Text(TEXT("Less power sends the ball low. More power lifts it."),L+26,T+192,18,Muted);
    Text(Play.Lights?TEXT("Lead the moving ring. It counts when the ball crosses the line."):
        TEXT("One point for a goal. Three for the gold ring."),L+26,T+239,18,Gold,false,true);
}
// Use a short dip between marks so the new camera does not jump on the cut.
double Cut=0.;
if(Play.Index+1<Willow::Count && Play.Phase==Willow::Stage::Flight)
    Cut=FMath::SmoothStep(0.,.16,.16+Shot.Age-Play.FlightLength());
else if(Play.Index>0) Cut=1.-FMath::SmoothStep(0.,.205,Play.Time-Play.ReadyAt);
if(Cut>0.) Rect(0,0,Width,Height,Fade(Ink,Cut));
