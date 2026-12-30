// The schematic follows the wheelbase, overhang and roof height of the selected model.
const float GX=Mid-395,GY=Height*.5f-266;
Dialog(GX,GY,790,532);
Text(TEXT("Garage"),GX+30,GY+23,33,White,false,true);
Text(W->Front.LaunchRace?TEXT("Choose your vehicle for the district circuit"):TEXT("Choose a vehicle and paint"),GX+30,GY+65,17,Muted);
CloseButton(GX+730,GY+24);
Rect(GX+30,GY+105,730,1,Rule);
const int Model=W->GarageModel;
const auto& Spec=Fleet::Models[Model];
const auto Color=W->GarageColor(W->FinishIndex);
for(int I=0;I<W->GarageFleet.Num();I++)
{
    float Row=GY+122+I*39;
    bool Selected=Model==I;
    bool Hot=Hit(GX+22,Row,258,37,EMenuPick::Model,I);
    if(Selected || Hot) Round(GX+22,Row,258,37,8,Selected?Chosen:Hover);
    Text(W->ModelName(I),GX+36,Row+9,19,Selected?Green:White,false,Selected);
    if(W->GarageFleet[I]<0) EndText(TEXT("Unavailable"),GX+267,Row+11,15,Muted);
    else if(Selected || Hot) Chev(GX+260,Row+19,1,5,Selected?Green:White);
}
const float L=GX+308;
Round(L,GY+124,452,207,12,Well);
Text(W->ModelName(Model),L+21,GY+143,22,White,false,true);
EndText(FString::Printf(TEXT("%.2f m"),Spec.HalfLength*.02),L+431,GY+146,17,Muted);
const float CX=L+226,Base=GY+295;
const float Unit=FMath::Min(148.f/Spec.HalfLength,106.f/Spec.Height);
const float Half=Spec.HalfLength*Unit,Roof=Base-Spec.Height*Unit;
const float R=Spec.Radius*100*Unit,Wheel=Spec.Axle*100*Unit;
const bool Tall=Model==Fleet::Truck || Model==Fleet::Van;
const bool Estate=Tall || Model==Fleet::Estate || Model==Fleet::Pearl || Model==Fleet::Hatch;
const float Back=CX-Half,Front=CX+Half,Hood=Base-R*2.22;
const FLinearColor PaintLine=FMath::Lerp(Color,White,.40f);
auto Body=[&](float X1,float Y1,float X2,float Y2){ Stroke(X1,Y1,X2,Y2,2.6f,PaintLine); };
float Shoulder=Estate?Back+5:Back+Half*.19f;
float BackRoof=Estate?Back+Half*.13f:CX-Half*.46f;
float FrontRoof=Tall?CX+Half*.58f:CX+Half*.26f;
float FrontGlass=Tall?Front-9:CX+Half*.60f;
Rect(Back-15,Base,Half*2+30,1.2,Rule);
Body(Back,Base-R*.69f,Back,Hood+4);
Body(Back,Hood+4,Shoulder,Hood);
Body(Shoulder,Hood,BackRoof,Roof+4);
Body(BackRoof,Roof+4,BackRoof+12,Roof);
Body(BackRoof+12,Roof,FrontRoof,Roof);
Body(FrontRoof,Roof,FrontGlass,Hood);
Body(FrontGlass,Hood,Front-4,Hood+7);
Body(Front-4,Hood+7,Front,Hood+13);
Body(Front,Hood+13,Front,Base-R*.69f);
Body(Front,Base-R*.69f,Back,Base-R*.69f);
Body(Shoulder,Hood,FrontGlass,Hood);
float Pillar=Tall?CX+Half*.17f:CX;
Body(Pillar,Roof,Pillar,Hood);
Rect(Pillar+7,Hood+6,11,2,Muted);
if(Fleet::Cab(Model)) Round(CX-15,Roof-7,30,7,2,Gold);
if(Model==Fleet::Truck) Body(Pillar,Roof,Pillar,Base-R*.69f);
for(float Sign:{-1.f,1.f})
{
    float Ax=CX+Sign*Wheel;
    Dot(Ax,Base-R,R+3,Well);
    Dot(Ax,Base-R,R,Muted);
    Dot(Ax,Base-R,R-2,Surface);
    Dot(Ax,Base-R,R*.51,Rule);
    Dot(Ax,Base-R,3,Muted);
}
const TCHAR* Finishes[]={TEXT("Vermilion"),TEXT("Deep blue"),TEXT("Pine"),TEXT("Amber"),TEXT("Silver"),TEXT("Graphite"),TEXT("Bay mint   ·   City pass")};
Text(TEXT("Paint"),L,GY+349,18,Muted);
EndText(Finishes[W->FinishIndex],GX+760,GY+349,18,White);
const float Pitch=462.f/W->Front.Paints();
for(int I=0;I<W->Front.Paints();I++)
{
    float AX=L+I*Pitch;
    bool Hot=Hit(AX,GY+375,Pitch-10,42,EMenuPick::Paint,I);
    if(I==W->FinishIndex || Hot) Round(AX,GY+375,Pitch-10,42,9,I==W->FinishIndex?White:Muted);
    Round(AX+3,GY+378,Pitch-16,36,7,W->GarageColor(I));
    if(I==W->FinishIndex)
    {
        const auto Mark=I==3 || I==4 || I==6?Ink:White;
        AX+=(Pitch-77)*.5f;
        Stroke(AX+27,GY+396,AX+32,GY+401,2.3,Mark);
        Stroke(AX+32,GY+401,AX+41,GY+390,2.3,Mark);
    }
}
bool DriveNow=Hit(L,GY+432,452,42,EMenuPick::Accept);
Round(L,GY+432,452,42,9,DriveNow?White:Green);
Text(W->Front.LaunchRace?TEXT("Drive to the start"):TEXT("Drive"),L+226,GY+443,20,Ink,true,true);
Text(TEXT("Up / Down    Vehicle         Left / Right    Paint"),GX+31,GY+493,16,Muted);
EndText(TEXT("Enter    Drive nearby         Esc    Close"),GX+760,GY+493,16,Muted);
