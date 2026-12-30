const bool Print=!F.Postcard.IsEmpty();
const float L=Mid-480,Top=CY-(Print?274:306),Right=L+960;
const FLinearColor Paper(.88,.86,.735),NavyPrint(.008,.045,.054),Dry(.221,.285,.277);
const FLinearColor PrintMint(.025,.25,.217),Sun(.94,.267,.075),LineInk(.53,.58,.49);
const auto Inked=GoldPass?Sun:PrintMint;
if(Print)
{
    Rect(0,0,Width,Height,NavyPrint);
    for(int I=-12;I<13;I++)
    {
        float Y=CY+I*45;
        Stroke(0,Y,Width,Y-Width*.095f,1,Fade(Paper,.06));
    }
    Rect(0,0,Width,8,Inked);
}
else Rect(0,0,Width,Height,Fade(Ink,.74f));
Round(L,Top,960,548,19,Paper);
Round(L,Top,960,127,19,NavyPrint);
Rect(L,Top+84,960,43,NavyPrint);
Seal(L+62,Top+60,32,Mint);
Text(TEXT("L U C I D     /     B A Y   C I T Y"),L+118,Top+27,18,Mint,false,true);
Text(TEXT("City pass"),L+115,Top+52,46,Cream,false,true);
EndText(FString::Printf(TEXT("%02d   /   07"),Total),Right-36,Top+37,35,Cream,true);
EndText(GoldPass?TEXT("ALL STAMPS COLLECTED"):TEXT("ACTIVITY STAMPS"),Right-36,Top+82,15,Mint,true);
const TCHAR* PrintNames[]={TEXT("CHROMA"),TEXT("Delivery"),TEXT("Transit"),TEXT("Willow Five"),
                          TEXT("Circuit"),TEXT("Signal Lost"),TEXT("Night Edition")};
for(int K=0;K<CityBook::Count;K++)
{
    const float X=L+96+K*128,Y=Top+204;
    const bool Has=Book.Stamped(CityBook::Page(K));
    const auto Active=Has?Inked:LineInk;
    Dot(X,Y,43,Active);Dot(X,Y,40,Paper);
    if(Has) Dot(X,Y,35,Active);
    Icon(K,X,Y,36,Has?Paper:Dry);
    Text(PrintNames[K],X,Top+261,17,Has?NavyPrint:Dry,true,true);
}
for(int I=0;I<76;I++) Rect(L+27+I*12,Top+311,7,1.5f,LineInk);
for(float A:{L,Right}) Dot(A,Top+311,9,NavyPrint);
auto Readout=[&](float X,int N,int Max,const TCHAR* Category)
{
    Text(Category,X,Top+346,16,Dry,false,true);
    Text(FString::Printf(TEXT("%02d / %02d"),N,Max),X-1,Top+378,31,NavyPrint,false,true);
};
int Races=0;
for(int K=0;K<5;K++) if(Book.Best(K)>0) ++Races;
Readout(L+43,Local::Log::Total(Book[BookKey::Visited]),5,TEXT("DISTRICTS"));
Readout(L+222,Local::Log::Total(W->Shops.Book.Done),12,TEXT("DELIVERIES"));
Readout(L+402,Local::Log::Total(Book[BookKey::Rides]),10,TEXT("ROUTES"));
Readout(L+574,Races,5,TEXT("CIRCUITS"));
Readout(L+754,FMath::Max(W->WillowGame.Best[0],W->WillowGame.Best[1]),15,TEXT("WILLOW BEST"));
Rect(L+43,Top+448,872,1.4,LineInk);
Dot(L+52,Top+495,8,Inked);
Text(GoldPass?TEXT("Bay Mint paint unlocked in the garage"):TEXT("Collect seven stamps to unlock Bay Mint paint."),
    L+75,Top+483,21,NavyPrint,false,true);
EndText(TEXT("BAY  /  01"),Right-45,Top+486,17,Dry,true);
if(!Print)
{
    Button(L,Top+568,161,TEXT("Back"),PickKind::Close,-1,false);
    Button(Right-208,Top+568,208,TEXT("Save pass"),PickKind::Export);
    Text(TEXT("Enter saves a copy to Pictures / LUCID"),Mid,Top+583,18,White,true);
}
