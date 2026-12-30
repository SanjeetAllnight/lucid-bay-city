const FVector Target=W->GatePoint(),Delta=Target-Here;
const double A=FRotator::NormalizeAxis(Delta.Rotation().Yaw-W->CarYaw);
const double Turn=FRotator::NormalizeAxis((W->GatePoint(1)-Target).Rotation().Yaw-Delta.Rotation().Yaw);
const bool Last=W->Gate==W->Gates.Num();
const TCHAR* Instruction=FMath::Abs(A)>145.?TEXT("Turn around"):
    FMath::Abs(A)>48.?(A>0?TEXT("Go right"):TEXT("Go left")):
    !W->Gate?TEXT("Start"):Last?TEXT("Finish"):
    FMath::Abs(Turn)<38.?TEXT("Straight"):Turn>0?TEXT("Turn right"):TEXT("Turn left");
FString Next=FString::Printf(TEXT("%s     %.0f m"),Instruction,Delta.Size2D()*.01);
float NW=Measure(Next,20,true).X+40;
Panel(Mid-NW*.5f,28,NW,47);
Text(Next,Mid,41,20,White,true,true);
FVector Screen=Project(Target+FVector(0,0,310));
float PX=Screen.X/S,PY=Screen.Y/S;
if(Screen.Z>0 && PX>36 && PX<Width-36 && PY>110 && PY<Height-165)
{
    auto Chevron=[&](float Y,FLinearColor Tint,float Thickness)
    {
        for(float Side:{-1.f,1.f})
            DrawLine((PX+Side*19)*S,(PY+Y-10)*S,PX*S,(PY+Y+5)*S,Tint,Thickness*S);
    };
    Chevron(0,Navy,10); Chevron(0,Last?Gold:Green,5);
    Chevron(15,Navy,10); Chevron(15,Last?Gold:Green,5);
}
const float CX=112,CY=Height-112;
Panel(CX-84,CY-84,168,168);
FBox Bounds(ForceInit);
Bounds+=Here;
for(FVector Corner:W->Gates) Bounds+=Corner;
const FVector Centre=Bounds.GetCenter();
const double ScaleFactor=66./FMath::Max(100.,Bounds.GetExtent().GetMax());
auto MapPoint=[&](FVector Point)
{
    FVector D=(Point-Centre)*ScaleFactor;
    return FVector2D(CX+D.Y,CY-D.X);
};
// Clip nearby street links to the inset. Preserve bridge gaps.
const double Range=75./ScaleFactor;
const int FirstX=FMath::Max(-Roads::Extent,FMath::FloorToInt((Centre.X-Range-CityPlan::NorthOffset)/CityPlan::Pitch));
const int LastX=FMath::Min(Roads::Extent,FMath::CeilToInt((Centre.X+Range-CityPlan::NorthOffset)/CityPlan::Pitch));
const int FirstY=FMath::Max(-Roads::Extent,FMath::FloorToInt((Centre.Y-Range)/CityPlan::Pitch));
const int LastY=FMath::Min(Roads::Extent,FMath::CeilToInt((Centre.Y+Range)/CityPlan::Pitch));
for(int I=FirstX;I<=LastX;I++) for(int J=FirstY;J<=LastY;J++)
{
    Roads::Node N{I,J};
    const FVector2D Start=MapPoint(FVector(N.X(),N.Y(),0));
    for(int D=0;D<=1;D++)
    {
        if(!Roads::Link(N,D)) continue;
        const auto NextNode=N.Next(D);
        auto End=MapPoint(FVector(NextNode.X(),NextNode.Y(),0));
        if(Start.X>CX+75 || End.X<CX-75 || Start.Y<CY-75 || End.Y>CY+75) continue;
        Stroke(FMath::Max(double(CX-75),Start.X),FMath::Min(double(CY+75),Start.Y),
            FMath::Min(double(CX+75),End.X),FMath::Max(double(CY-75),End.Y),
            Roads::Class(N,D)==CityPlan::Road::Local?1.f:1.6f,Rule);
    }
}
for(int I=0;I<W->Gates.Num();I++)
{
    auto P=MapPoint(W->GatePoint(I)),Q=MapPoint(W->GatePoint(I+1));
    Stroke(P.X,P.Y,Q.X,Q.Y,3,I==0?Green:Muted);
}
auto Goal=MapPoint(Target),Player=MapPoint(Here);
Text(TEXT("N"),CX+65,CY-75,14,White,true,true);
Dot(Goal.X,Goal.Y,7,Navy);
Dot(Goal.X,Goal.Y,4,Gold);
Dot(Player.X,Player.Y,13,Ink);
Pointer(Player.X,Player.Y,W->CarYaw,8,White);
