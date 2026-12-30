// CHROMA uses the regular HUD palette, with the lens left unobstructed.
// All of these marks disappear on the actual captured frame.
const auto& Album=W->Photo;
const int Made=Album.Collected();
const bool Complete=Made==Chroma::Count;
const FString CountText=FString::Printf(TEXT("%d / %d"),Made,Chroma::Count);
if(Album.Sheet)
{
    const float L=Mid-464,T=Height*.5f-366;
    Dialog(L,T,928,732);
    Text(TEXT("CHROMA    /    EAST MARKET"),L+30,T+23,15,Green,false,true);
    Text(TEXT("Market loop"),L+30,T+45,31,White,false,true);
    EndText(Complete?FString(TEXT("Series complete")):CountText+TEXT("    prints"),L+898,T+49,20,Complete?Green:White,true);
    for(int I=0;I<Chroma::Count;++I)
    {
        const int K=(I+Chroma::Lab)%Chroma::Count;
        const float X=L+30+444*(I%2),Y=T+97+284*(I/2);
        const float A=424,B=232;
        Round(X,Y,A,B,6,Well);
        if(UTexture2D* Image=W->Prints[K])
        {
            const float Ratio=FMath::Min(A/Image->GetSizeX(),B/Image->GetSizeY());
            const float IW=Ratio*Image->GetSizeX(),IH=Ratio*Image->GetSizeY();
            DrawTexture(Image,(X+(A-IW)*.5f)*S,(Y+(B-IH)*.5f)*S,IW*S,IH*S,0,0,1,1);
        }
        else
        {
            // Missing frames double as a field guide to the four elevations.
            Pointer(X+A*.5f,Y+86,K*90.,13,Muted);
            Text(Album.Loading[K]?FString(TEXT("Developing…")):
                FString::Printf(TEXT("%s side of the block"),Chroma::Sides[K]),X+A*.5f,Y+119,19,Muted,true);
        }
        Text(FString::Printf(TEXT("0%d"),I+1),X,Y+B+11,16,Muted,false,true);
        Text(Chroma::Names[K],X+33,Y+B+9,19,White,false,true);
        EndText(FString::Printf(TEXT("No. %d"),StreetPattern::Side(Chroma::Row,Chroma::Column,K).Address),X+A,Y+B+11,16,Muted);
    }
    Rect(L+30,T+667,868,1,Rule);
    Text(TEXT("Originals     Pictures / LUCID"),L+30,T+691,17,Muted);
    if(Complete) Text(TEXT("Night Edition    ·    18:00 – 22:00    ·    M then G"),L+473,T+691,17,Green,true);
    HintKey(TEXT("G"),TEXT("Back to camera"),L+734,T+686);
    return;
}

const FVector Center=Chroma::Center();
const FVector D=Here-Center;
const bool Nearby=FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<9700.;
const int Framed=Album.Framed;
int Next=-1;
double Closest=DBL_MAX;
for(int K=0;K<Chroma::Count;++K) if(Album.Prints[K].IsEmpty())
{
    const double Dist=FVector::DistSquared2D(Here,Chroma::Sign(K));
    if(Dist<Closest) { Closest=Dist; Next=K; }
}
const int Focal=FMath::RoundToInt(18./FMath::Tan(FMath::DegreesToRadians(Album.Fov*.5)));
Panel(28,28,309,78);
Text(TEXT("CHROMA"),46,43,17,Green,false,true);
EndText(FString::Printf(TEXT("%d mm"),Focal),318,43,17,White);
if(Nearby)
{
    Text(Complete?TEXT("Series complete"):TEXT("Market loop"),46,70,20,White,false,true);
    EndText(CountText,318,70,19,Complete?Green:Muted);
}
else Text(TEXT("M  then  C    ·    East Market walk"),46,71,17,White);

if(Nearby && !Complete)
{
    // North-up sketch of the ring of pavements. The player arrow rotates
    // independently so the next turn is clear even with the shop behind you.
    const float X=Width-122,Y=126;
    Panel(X-94,Y-98,188,192);
    const float Units=78.f/FMath::Max(5700.,FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y)));
    Text(TEXT("N"),X,Y-91,14,Muted,true,true);
    for(int K=0;K<Chroma::Count;++K)
    {
        const auto Side=Chroma::Normal(K),Across=Chroma::Normal((K+1)%4);
        const auto A=(Side+Across)*4000*Units,B=(Side-Across)*4000*Units;
        Stroke(X+A.Y,Y-A.X,X+B.Y,Y-B.X,14,Rule);
    }
    for(int K=0;K<Chroma::Count;++K)
    {
        const FVector P=(Chroma::Sign(K)-Center)*Units;
        const bool Got=!Album.Prints[K].IsEmpty();
        Dot(X+P.Y,Y-P.X,7,Ink);
        Dot(X+P.Y,Y-P.X,5,Got?Green:K==Next?Gold:White);
        if(!Got) Dot(X+P.Y,Y-P.X,2.6,Ink);
    }
    const float PX=X+D.Y*Units,PY=Y-D.X*Units;
    Dot(PX,PY,10,Ink);
    Pointer(PX,PY,W->GetControlRotation().Yaw,8,Gold);
}

// Corner marks frame a recognized fascia and leave the sign itself clear.
const bool Locked=Framed>=0;
FVector2D Focus(Mid,Height*.5);
FVector2D HalfFrame(34,22);
if(Locked)
{
    FBox2D Bounds(ForceInit);
    const FVector Across=Chroma::Normal((Framed+1)%Chroma::Count)*(.5*StreetPattern::ShopWidth);
    const FVector Up(0,0,.5*StreetPattern::FasciaHeight);
    for(double X:{-1.,1.}) for(double Y:{-1.,1.})
    {
        FVector2D Pixel;
        const FVector Corner=Chroma::Sign(Framed)+X*Across+Y*Up;
        if(PlayerOwner->ProjectWorldLocationToScreen(Corner,Pixel,true)) Bounds+=Pixel/S;
    }
    if(Bounds.bIsValid)
    {
        Focus=Bounds.GetCenter();
        HalfFrame=Bounds.GetExtent()+FVector2D(12,10);
    }
}
const FLinearColor Mark=Locked?Green:Fade(White,.74f);
for(int A:{-1,1}) for(int B:{-1,1})
{
    float X=Focus.X+A*HalfFrame.X,Y=Focus.Y+B*HalfFrame.Y;
    for(int Pass:{0,1})
    {
        const auto Tone=Pass?Mark:Fade(Ink,.62f);
        Stroke(X,Y,X-A*12,Y,Pass?2:4,Tone);
        Stroke(X,Y,X,Y-B*10,Pass?2:4,Tone);
    }
}
if(Album.NoticeTime>0)
    Notice(Album.Notice,Height-91,FMath::SmoothStep(0.f,.24f,Album.NoticeTime));
else if(Locked && Album.Prints[Framed].IsEmpty())
    Notice(FString(Chroma::Names[Framed])+TEXT("    ·    In frame"),Height-91);
else if(Nearby && Next>=0)
    Notice(FString::Printf(TEXT("%s    ·    %s side    ·    Frame the sign from across the street"),
        Chroma::Names[Next],Chroma::Sides[Next]),Height-91);

Panel(Mid-252,Height-75,504,48);
float NX=HintKey(TEXT("Click"),TEXT("Shoot"),Mid-236,Height-64);
NX=HintKey(TEXT("Wheel"),TEXT("Zoom"),NX,Height-64);
NX=HintKey(TEXT("G"),TEXT("Prints"),NX,Height-64);
NX=HintKey(TEXT("H"),TEXT("Hide"),NX,Height-64);
HintKey(TEXT("C"),TEXT("Stow"),NX,Height-64);
