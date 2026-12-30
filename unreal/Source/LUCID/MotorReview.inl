// Signed forward and right offsets in centimetres from the actual car.
// Negative models address the two original Canal Avenue parked vehicles.
struct MotorView {int Model; double Along,Across,Height,Hour,Storm;};
static constexpr MotorView Route[]={
    {-1,476,-348,102,16.5,0},{-1,-490,-342,91,19,1},
    {-2,459,-354,122,12,0},{Fleet::Saloon,452,-355,94,17,0},
    {Fleet::Hatch,-391,-348,101,15,0},{Fleet::Garnet,417,-339,98,16.6,0},
    {Fleet::CityCab,424,-409,114,13,0},{Fleet::Estate,-442,-404,109,17.5,.25},
    {Fleet::Van,457,-425,115,14,0},{Fleet::Truck,647,-584,161,16,0},
    {Fleet::Bus,812,-714,167,18,0},{Fleet::Garnet,-478,-318,90,20,1},
    {-1,397,-228,71,17,0},{-1,397,-228,71,17,1}};
constexpr int Hold=53;
int Slot=Frame/Hold;
if(Slot>=UE_ARRAY_COUNT(Route)){PC->ConsoleCommand(TEXT("quit"));return;}
const auto& View=Route[Slot];
FVector P=View.Model==-1?FVector(-5400,664,0):FVector(-5300,-664,0);
FVector Forward(View.Model==-1?1.:-1.,0,0);
if(View.Model>=0)
{
    const auto& C=Motion->ReviewCar(View.Model);
    P=FVector(C.X(),C.Y(),0);
    Forward=FVector(C.Body.FX,C.Body.FY,0);
}
P.Z=ActiveGround(P);
FVector Eye=P+View.Along*Forward+View.Across*FVector(-Forward.Y,Forward.X,0)+FVector(0,0,View.Height);
SetActorLocation(Eye-FVector(0,0,174));
double Look=View.Model>=Fleet::Truck?143.:View.Model==Fleet::Van?99.:74.;
PC->SetControlRotation((P+FVector(0,0,Look)-Eye).Rotation());
Life->Clock.Hour=View.Hour;
Rain=View.Storm;
WeatherMode=Rain>.5?1:Rain>0?3:2;
Weather(Dt);
Life->Tick(Dt);
Pedestrians->Tick(Dt,Rain,GetActorLocation());
Motion->Tick(Dt,Rain);
HideUI=true;
if(++Frame%Hold==51)
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Motor%02d.png"),Slot),false,false);
return;
