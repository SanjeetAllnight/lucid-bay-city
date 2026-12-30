// Twelve views for -DayReview only. The six matching shots at East Market
// isolate time and weather. Then follow the player's district travel points.
constexpr int Span=300;
const int Shot=Frame/Span;
if(Shot>=12) {PC->ConsoleCommand(TEXT("quit"));return;}
int Zone=Shot<6?0:(Shot-6)%5;
FVector P=Districts::Stop(Zone);
if(Shot<6 || Shot==11) P=Bay::Start;
if(Shot==8) P=Court::Freight()+FVector(-2560,-2750,0);
if(Shot==9) P=FVector(Southbank::NorthLip-850,8000,0);
P.Z=ActiveGround(P);
SetActorLocation(P);
PC->SetControlRotation(FRotator(Shot==8?22:Shot==9?-5:8,Shot==8?45:Shot==9?180:Zone==4?90:0,0));
constexpr double Hours[]={6.25,12.,22.,6.25,12.,22.,8.,9.,14.,18.,20.,23.};
C.Hour=Hours[Shot];
Rain=(Shot>=3 && Shot<=5) || Shot==11?1.f:0.f;
WeatherMode=Rain>0?1:2;
HideUI=true;
