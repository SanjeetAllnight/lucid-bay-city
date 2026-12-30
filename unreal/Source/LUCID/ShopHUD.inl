const auto& Rounds=W->Shops;
const auto& Logbook=Rounds.Book;
const int Id=Rounds.Directory?Rounds.Selected:Rounds.Chat;
const auto& Store=Local::Stores[Id];
const bool Open=W->ShopOpen(Id);
const bool CanWait=W->CanWaitForShop(Id);
const FString WaitLabel=FString::Printf(TEXT("Wait until %02d:00    W"),Local::Doors[Id].Opens);
auto Title=[](int K){
    return FString::Printf(TEXT("%d   %s"),Local::Doors[K].Number(),Local::Stores[K].Shop);
};
auto Hours=[](int K){
    const auto& Doorway=Local::Doors[K];
    return FString::Printf(TEXT("%02d:00 – %02d:00"),Doorway.Opens,Doorway.Closes);
};
auto Button=[&](float X,float Y,float A,const TCHAR* Label,EMenuPick Action,bool Primary=false)
{
    bool Hot=Hit(X,Y,A,42,Action);
    Round(X,Y,A,42,9,Primary?(Hot?White:Green):(Hot?Hover:Well));
    Text(Label,X+A*.5f,Y+12,18,Primary?Ink:White,true,true);
};
if(Rounds.Chat>=0)
{
    const bool Drop=Logbook.Target()==Id;
    const bool Reply=!Rounds.Reply.IsEmpty();
    const bool Offer=Open && !Reply && Logbook.Parcel<0;
    const bool Take=Offer || Drop;
    const int To=Local::Other(Id);
    FString Body;
    if(Reply) Body=Rounds.Reply;
    else if(Drop) Body=Open?FString::Printf(TEXT("A delivery from %s? I'll take it here, thank you."),Local::Stores[Logbook.Parcel].Shop):
        FString(TEXT("The shop is closed. You can leave the parcel in the brass night drop."));
    else if(!Open) Body=TEXT("We're closed. Our collection hours are ")+Hours(Id)+TEXT(".");
    else if(Offer) Body=(Rounds.Recognised?FString(TEXT("Good to see you again. ")):FString())+Store.Ask;
    else Body=FString::Printf(TEXT("You've got a package for %s. Look for number %d at %s."),
        Local::Stores[Logbook.Target()].Name,Local::Doors[Logbook.Target()].Number(),Local::Stores[Logbook.Target()].Shop);
    const auto Lines=WrapText(Body,644,21);
    const float X=Mid-352,B=143+Lines.Num()*26+(Offer?39:0),Y=Height-B-37;
    Panel(X,Y,704,B);
    Dot(X+29,Y+32,4.5f,Open?Green:Gold);
    Text(Open?FString(Store.Name):FString(TEXT("Closed")),X+45,Y+21,21,Open?Green:Gold,false,true);
    EndText(Title(Id),X+675,Y+23,18,Muted);
    for(int N=0;N<Lines.Num();N++) Text(Lines[N],X+27,Y+60+26*N,21,White);
    if(Offer)
    {
        Text(Store.Package,X+27,Y+B-110,18,Gold,false,true);
        EndText(TEXT("To ")+Title(To),X+677,Y+B-110,18,Muted);
    }
    if(Take) Button(X+441,Y+B-64,236,Drop?(Open?TEXT("Hand over     Enter"):TEXT("Leave parcel     Enter")):TEXT("Accept     Enter"),EMenuPick::Accept,true);
    else Button(X+506,Y+B-64,171,TEXT("Close     Enter"),EMenuPick::Accept,true);
    if(CanWait) Button(X+25,Y+B-64,215,*WaitLabel,EMenuPick::WaitShop);
    else if(Take) Button(X+25,Y+B-64,159,TEXT("Later    Esc"),EMenuPick::Close);
    if(Rounds.SaveFailed) Text(TEXT("Progress in memory only"),X+(CanWait?255:196),Y+B-52,16,Gold);
    return;
}
const float L=Mid-512,T=Height*.5f-312;
const int Active=Logbook.Parcel;
Dialog(L,T,1024,624);
Text(TEXT("Local deliveries"),L+30,T+25,33,White,false,true);
const FString Total=FString::Printf(TEXT("%d / %d stamps     ·     %d shopkeepers     ·     %d stops"),
    Logbook.Total(Logbook.Done),Local::Count,Logbook.Total(Logbook.Met),Logbook.Total(Logbook.Platforms));
EndText(Total,L+931,T+35,17,Muted);
CloseButton(L+959,T+23);
Rect(L+28,T+78,968,1,Rule);
for(int I=0;I<Local::Pairs;I++)
{
    const float Y=T+98+73*I;
    const int First=I*2;
    Text(Districts::Names[Local::Doors[First].District()],L+32,Y,15,Muted,false,true);
    for(int J=0;J<2;++J)
    {
        int K=First+J;
        float X=L+28+232*J;
        bool Selected=K==Id;
        bool Hot=Active<0 && Hit(X,Y+21,223,39,EMenuPick::Counter,K);
        Round(X,Y+21,223,39,8,Selected?Chosen:Hot?Hover:Well);
        Dot(X+17,Y+40,4.5f,!Rounds.Ready[K]?Rule:Logbook.Delivered(K)?Gold:
            W->ShopOpen(K)?Green:Muted);
        Text(Local::Stores[K].Shop,X+31,Y+31,18,Selected?Green:White,false,true);
        if(Logbook.Delivered(K))
        {
            Stroke(X+192,Y+41,X+197,Y+46,2,Gold);
            Stroke(X+197,Y+46,X+207,Y+34,2,Gold);
        }
        else if(Selected) Chev(X+199,Y+41,1,6,Green);
    }
}
const float X=L+514;
Round(X,T+98,482,426,13,Well);
const bool Carry=Active>=0;
const int Origin=Carry?Active:Id;
const int Target=Local::Other(Origin);
const auto& From=Local::Stores[Origin];
const auto& To=Local::Stores[Target];
Text(Carry?TEXT("IN YOUR BAG"):TEXT("PICKUP"),X+24,T+122,16,Carry?Gold:Green,false,true);
EndText(Districts::Names[Local::Doors[Origin].District()],X+458,T+122,17,Muted);
Text(From.Package,X+24,T+155,27,White,false,true);
for(int J=0;J<2;++J)
{
    const int K=J?Target:Origin;
    const float Y=T+218+77*J;
    const bool HereOpen=W->ShopOpen(K);
    Dot(X+35,Y+9,7,J?Gold:Green);
    Dot(X+35,Y+9,3,Well);
    if(!J) Rect(X+34,Y+19,2,57,Rule);
    Text(Title(K),X+57,Y-2,20,White,false,true);
    Text(FString(J?To.Name:From.Name)+TEXT("   ·   ")+Hours(K),X+57,Y+25,17,Muted);
    EndText(HereOpen?TEXT("Open"):J?TEXT("Night drop"):TEXT("Closed"),X+457,Y,16,HereOpen?Green:Gold);
}
Rect(X+24,T+359,434,1,Rule);
const auto Distance=FVector::Dist2D(Here,Rounds.Approach[Carry?Target:Origin])*.01;
const FString DistanceText=FString::Printf(TEXT("%.0f m to %s   ·   No time limit"),Distance,Carry?TEXT("delivery"):TEXT("pickup"));
Text(DistanceText,X+24,T+380,18,Muted);
if(Carry)
{
    Button(X+24,T+455,212,TEXT("Resume     Enter"),EMenuPick::Accept,true);
    Button(X+246,T+455,212,TEXT("Cancel delivery"),EMenuPick::Clear);
    Text(TEXT("Deliver this parcel before taking another."),X+24,T+411,17,Gold);
}
else if(Rounds.Ready[Id] && Rounds.Ready[Target])
{
    Button(X+24,T+455,212,TEXT("Pin door     Enter"),EMenuPick::Accept);
    if(W->Driven<0) Button(X+246,T+455,212,TEXT("Visit     Space"),EMenuPick::VisitStop,true);
    else Text(TEXT("Exit car to visit"),X+276,T+467,17,Muted);
    if(CanWait)
    {
        const bool Over=Hit(X+236,T+405,220,37,EMenuPick::WaitShop);
        Round(X+236,T+405,220,37,7,Over?Chosen:Surface);
        Text(WaitLabel,X+346,T+414,17,Gold,true,true);
    }
    if(Rounds.Guide>=0)
    {
        if(Hit(X+21,T+407,208,32,EMenuPick::Clear)) Round(X+21,T+407,208,32,7,Hover);
        Text(TEXT("Clear pin     Backspace"),X+25,T+414,16,Green);
    }
    else if(CanWait)
    {
        const int ClockMinutes=int(W->Life->Clock.Hour*60);
        Text(FString::Printf(TEXT("City time     %02d:%02d"),ClockMinutes/60,ClockMinutes%60),X+25,T+414,17,Muted);
    }
}
else Text(TEXT("Doorway temporarily blocked"),X+24,T+466,18,Gold);
Rect(L+29,T+545,967,1,Rule);
if(!Carry) HintKey(TEXT("Arrows"),TEXT("Choose shop"),L+31,T+572);
else HintKey(TEXT("Enter"),TEXT("Resume"),L+31,T+572);
HintKey(TEXT("Esc"),TEXT("City map"),L+242,T+572);
if(Carry) HintKey(TEXT("Backspace"),TEXT("Cancel delivery"),L+422,T+572);
if(Rounds.SaveFailed) EndText(TEXT("Progress is in memory only"),L+993,T+578,16,Gold);
else if(!Carry) EndText(TEXT("Each direction earns a stamp"),L+993,T+578,17,Muted);
