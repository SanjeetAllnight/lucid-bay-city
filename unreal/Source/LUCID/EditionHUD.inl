// The same canvas serves as a print proof and a full-viewport export. Keep
// buttons outside the inked area and suppress them on the saved frame.
const bool Printing=W->Photo.PendingFace==Chroma::EditionShot;
const float L=Mid-670,T=Height*.5f-(Printing?348.f:382.f);
const FLinearColor Stock(.896f,.844f,.712f),Blue(.008f,.062f,.067f),Red(.77f,.103f,.039f);
const FLinearColor Caption(.107f,.147f,.147f);
Rect(0,0,Width,Height,Stock);
Rect(L,T,1340,4,Blue);
Text(TEXT("C H R O M A     /     P R I N T   G A L L E R Y"),L,T+16,18,Blue,false,true);
Text(TEXT("EAST MARKET    /    BAY CITY"),L+342,T+16,18,Blue,false,true);
const int Minutes=W->Photo.EditionTime;
EndText(FString::Printf(TEXT("EVENING SHOW      %02d:%02d"),Minutes/60,Minutes%60),L+1340,T+16,18,Blue,true);
Rect(L,T+48,1340,1.5,Blue);

// A rotating-shutter motif and the district's illuminated skyline.
Rect(L,T+72,311,601,Blue);
const float CX=L+155,CY=T+228;
Dot(CX,CY,123,Stock);
Dot(CX,CY,119,Blue);
Dot(CX,CY,107,Red);
for(int K=0;K<20;++K)
{
    const double Angle=UE_DOUBLE_PI*K/10.;
    Stroke(CX+110*cos(Angle),CY+110*sin(Angle),CX+116*cos(Angle),CY+116*sin(Angle),1.5,Stock);
}
for(int K=0;K<6;K++)
{
    double A=UE_DOUBLE_PI*K/3.,B=A+1.255;
    Stroke(CX+107*cos(A),CY+107*sin(A),CX+47*cos(B),CY+47*sin(B),4,Blue);
}
Dot(CX,CY,48,Blue);
Rect(L+6,T+277,300,116,Blue);
constexpr int Rise[]={65,38,85,113,92,51,61,100,54,73};
for(int I=0;I<10;I++)
{
    float X=L+18+I*27.7f,Bottom=T+337;
    Rect(X,Bottom-Rise[I],28,Rise[I],Blue);
    if(I==3 || I==7) Rect(X+19,Bottom-Rise[I]-24,2,25,Blue);
    for(int R=0;R<Rise[I]/11-1;R++) for(int J=0;J<2;J++)
        if((R*7+J*3+I*11)%9<4)
            Rect(X+5+J*10,Bottom-Rise[I]+8+R*11,5,5,(I+R)%4?Stock:Red);
}
Text(TEXT("Night"),L+22,T+357,90,Stock,false,true);
Text(TEXT("Edition"),L+22,T+440,90,Stock,false,true);
Rect(L+26,T+559,258,1.6,Stock);
Text(TEXT("Four corners"),L+26,T+583,26,Stock,false,true);
Text(TEXT("One market block"),L+26,T+618,22,Stock);
for(int I=0;I<4;I++)
{
    const int K=(Chroma::Lab+I)%4;
    const float X=L+342+(I%2)*513,Y=T+72+(I/2)*316;
    const float A=485,B=272.8f;
    Rect(X,Y,A,B,Blue);
    if(auto* Image=W->Prints[K].Get())
    {
        const double Scale=FMath::Min(double(A)/Image->GetSizeX(),double(B)/Image->GetSizeY());
        const double IW=Scale*Image->GetSizeX(),IH=Scale*Image->GetSizeY();
        DrawTexture(Image,(X+(A-IW)*.5)*S,(Y+(B-IH)*.5)*S,IW*S,IH*S,0,0,1,1);
    }
    Text(FString::Printf(TEXT("0%d"),I+1),X,Y+B+9,19,Red,false,true);
    Text(Chroma::Names[K],X+37,Y+B+9,19,Blue,false,true);
    const int Address=StreetPattern::Side(Chroma::Row,Chroma::Column,K).Address;
    EndText(FString::Printf(TEXT("%s    /    No. %d"),Chroma::Sides[K],Address),X+A,Y+B+10,17,Caption);
}
Rect(L,T+698,1340,3,Blue);
if(!Printing)
{
    const float Base=T+723;
    if(W->Photo.NoticeTime>0) Text(W->Photo.Notice,L,Base+8,20,Blue,false,true);
    else Text(TEXT("Take a copy of tonight's exhibition"),L,Base+8,20,Blue,false,true);
    Round(L+745,Base,595,45,9,Blue);
    HintKey(TEXT("Enter"),TEXT("Save PNG"),L+768,Base+10);
    HintKey(TEXT("G"),TEXT("Contact sheet"),L+954,Base+10);
    HintKey(TEXT("Esc"),TEXT("Return"),L+1196,Base+10);
}
