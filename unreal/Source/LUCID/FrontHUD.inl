// Bay City title, pause, guide and player preferences. Hit rectangles are
// defined beside their painted controls, as in the map and garage.
using ViewPage=ECityPage;
using PickKind=EMenuPick;
using BookKey=CityBook::Log;
using PrefKey=CityBook::Options;
const auto& F=W->Front;
const auto& Book=F.Book;
const int Total=Local::Log::Total(Book[BookKey::Stamps]);
const float CY=Height*.5f;
const bool GoldPass=Book.Complete();
const FLinearColor Cream(.996f,.96f,.855f),Coral(1.f,.37f,.176f);
const FLinearColor Mint(.36f,.89f,.74f);
const auto PassTint=GoldPass?Gold:Mint;
const TCHAR* Courses[]={TEXT("Market Run"),TEXT("Meridian Mile"),TEXT("Night Freight"),TEXT("Twin Bridges"),TEXT("Willow Loop")};
const int Distances[]={640,960,1280,1120,960};
const FLinearColor Hues[]={Mint,Gold,{.43,.74,1.},{.68,.94,.46},Coral,{.65,.63,1.},{1.,.55,.69}};
#include "CityGlyphs.inl"
auto CityPass=[&](float Right,float Y)
{
    float X=Right-226;
    bool Over=Hit(X,Y,226,74,PickKind::Passport);
    Round(X,Y,226,74,13,Over?Chosen:Navy);
    Keycap(TEXT("P"),X+14,Y+13,Over);
    Text(TEXT("City pass"),X+50,Y+16,19,White,false,true);
    EndText(FString::Printf(TEXT("%d / 7"),Total),Right-15,Y+17,17,PassTint,true);
    for(int I=0;I<CityBook::Count;I++)
        Round(X+15+I*28.5f,Y+52,24,5,2.5,Book.Stamped(CityBook::Page(I))?PassTint:Rule);
};
auto Heading=[&](float X,float Y,float A,const TCHAR* Title)
{
    Text(Title,X+30,Y+22,34,Cream,false,true);
    CloseButton(X+A-66,Y+21);
    Rect(X+30,Y+81,A-60,1,Rule);
};
auto Button=[&](float X,float Y,float A,const FString& Label,PickKind Kind,int Id=-1,bool Primary=true)
{
    const bool Over=Hit(X,Y,A,48,Kind,Id);
    Round(X,Y,A,48,9,Primary?(Over?White:Mint):(Over?Rule:Well));
    Text(Label,X+A*.5f,Y+14,20,Primary?Ink:White,true,true);
};
auto Paragraph=[&](const FString& Copy,float X,float Y,float A,float Size,FLinearColor Color)
{
    for(const auto& Row:WrapText(Copy,A,Size))
    {
        Text(Row,X,Y,Size,Color);
        Y+=Size+6;
    }
    return Y;
};
auto Nudge=[&](float X,float Y,int D,int Id)
{
    const bool Over=Hit(X,Y,38,38,D<0?PickKind::Previous:PickKind::Next,Id);
    Round(X,Y,38,38,9,Over?Chosen:Well);
    Chev(X+19,Y+19,D,6,Over?Mint:White);
};
if(F.Page==ViewPage::Main)
{
    if(!Curtain)
    {
        TArray<FColor> Stops;
        for(int I=0;I<256;I++)
        {
            const float U=I/255.f;
            Stops.Emplace(255,255,255,uint8(252.f*(1.-FMath::SmoothStep(0.f,1.f,U))));
        }
        Curtain=UTexture2D::CreateTransient(256,1,PF_B8G8R8A8,NAME_None,
            TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Stops.GetData()),Stops.Num()*sizeof(FColor)));
        Curtain->Filter=TF_Bilinear;
        Curtain->AddressX=Curtain->AddressY=TA_Clamp;
        Curtain->NeverStream=true;
        Curtain->UpdateResource();
    }
    const float Anchor=FMath::Clamp(Width*.074f,86.f,190.f);
    const float T=CY-314.f;
    Rect(0,0,Width,Height,FLinearColor(.0015,.004,.009,F.Title?.08:.46));
    DrawTexture(Curtain,0,0,FMath::Max(910.f,Width*.68f)*S,Height*S,0,0,1,1,FLinearColor(.002,.008,.013));
    // Light over the harbour is the same mark printed on the city pass.
    Seal(Anchor+22,T+24,23,Mint);
    Text(TEXT("B A Y    C I T Y"),Anchor+65,T+12,22,Mint,false,true);
    if(F.Title)
    {
        float Left=Anchor-5;
        for(TCHAR Letter:FString(TEXT("LUCID")))
        {
            FString Glyph=FString::Chr(Letter);
            Text(Glyph,Left,T+46,110,Cream,false,true);
            Left+=Measure(Glyph,110,true).X+9;
        }
    }
    else Text(TEXT("Paused"),Anchor-3,T+63,74,Cream,false,true);
    const FString First=F.Title?(Book[BookKey::Played]?TEXT("Continue"):TEXT("Enter the city")):TEXT("Resume");
    const FString Names[]={First,TEXT("City guide"),TEXT("Controls"),TEXT("Settings"),TEXT("Credits"),TEXT("Quit game")};
    const bool Trouble=F.Problem() || W->Shops.SaveFailed || !W->WillowGame.Saved;
    FString Where=Districts::Names[Districts::Zone(F.Title?FVector(Book[BookKey::X],Book[BookKey::Y],0):W->GetActorLocation())];
    int M=F.Title?Book[BookKey::Minute]:int(W->Life->Clock.Hour*60.);
    const FString Detail=F.Title && !Book[BookKey::Played]?FString(TEXT("Canal Avenue   /   Free roam")):
        FString::Printf(TEXT("%s    /    %02d:%02d"),*Where,M/60,M%60);
    Text(Detail,Anchor+1,T+170,20,White);
    for(int I=0;I<6;I++)
    {
        const float Y=T+227+I*56.f;
        const bool Hot=Hit(Anchor-13,Y,336,49,PickKind::Main,I);
        const bool Focus=F.Main==I;
        if(Focus || Hot)
        {
            Round(Anchor-13,Y,336,49,9,Focus?Mint:Hover);
            Arrow(Anchor+294,Y+24,9,Focus?Ink:Mint);
        }
        Text(Names[I],Anchor+5,Y+13,23,Focus?Ink:Hot?Mint:Cream,false,true);
    }
    if(Trouble)
        Paragraph(TEXT("Some progress could not be saved. Check disk space and your LUCID save folder."),
            Anchor,T+577,494,17,Gold);
    else
    {
        float End=HintKey(TEXT("Enter"),TEXT("Select"),Anchor,T+593);
        HintKey(TEXT("Esc"),F.Title?TEXT("Quit"):TEXT("Resume"),End,T+593);
    }
    CityPass(Width-44,Height-116);
    if(F.Title && !F.Steady() && F.Age<.72) Rect(0,0,Width,Height,Fade(Ink,1.f-FMath::SmoothStep(.05f,.72f,F.Age)));
    return;
}
if(F.Page==ViewPage::Guide)
{
#include "GuideHUD.inl"
}
else if(F.Page==ViewPage::Pass)
{
#include "PassHUD.inl"
}
else if(F.Page==ViewPage::Controls || F.Page==ViewPage::Options || F.Page==ViewPage::Credits)
{
#include "PreferencesHUD.inl"
}
else
{
    const bool Quit=F.Page==ViewPage::Quit;
    const bool Reset=F.Page==ViewPage::Restart;
    const float L=Mid-282,T=CY-134;
    Dialog(L,T,564,268);
    Text(Quit?TEXT("Leave Bay City?"):Reset?TEXT("Restart Signal Lost?"):TEXT("Return the parcel?"),
         L+28,T+27,30,Cream,false,true);
    const bool Trouble=F.Problem() || W->Shops.SaveFailed || !W->WillowGame.Saved;
    const FString Why=Quit?(Trouble?TEXT("Some progress couldn't be saved. Check disk space before leaving."):
        F.Title?TEXT("Close the game and return to your desktop."):
        TEXT("You’ll return on foot. Records, photographs, parcels and mission progress are saved. Live runs and rides end here.")):
        Reset?TEXT("This clears your readings and relay progress. Your city pass and other activities stay with you."):
              TEXT("This ends your current delivery. You can pick it up again at the sender’s shop.");
    Paragraph(Why,L+28,T+84,505,20,Quit && Trouble?Gold:Muted);
    Button(L+28,T+193,241,TEXT("Go back"),PickKind::Answer,0,F.Answer==0);
    Button(L+294,T+193,241,Quit?TEXT("Quit game"):Reset?TEXT("Restart"):TEXT("Return parcel"),PickKind::Answer,1,F.Answer==1);
}
if(F.MessageTime>0 && F.Postcard.IsEmpty()) Notice(F.Message,Height-15,FMath::SmoothStep(0.f,.33f,F.MessageTime));
