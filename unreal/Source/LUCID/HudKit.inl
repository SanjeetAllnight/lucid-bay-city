// Native-resolution canvas kit. Layout values use the 1440 x 810 safe area.
const FLinearColor White(.93,.95,.96),Muted(.55,.62,.67),Green(.37,.88,.73),Gold(1.,.70,.33);
const FLinearColor Navy(.007,.011,.016,.87),Surface(.009,.014,.020,.985);
const FLinearColor Well(.019,.027,.036),Rule(.066,.084,.099),Ink(.008,.023,.022);
const FLinearColor Chosen(.034,.104,.097),Hover(.041,.057,.069);
auto Fade=[](FLinearColor C,float A){C.A*=FMath::Clamp(A,0.f,1.f);return C;};
auto Rect=[&](float X,float Y,float A,float B,FLinearColor C)
{
    if(A>0 && B>0 && C.A>0) DrawRect(C,X*S,Y*S,A*S,B*S);
};
// Generate one soft circle for dots and nine-slice corners. All sizes share it.
if(!CornerMask)
{
    TArray<FColor> Pixels;
    Pixels.Reserve(64*64);
    for(int Y=0;Y<64;++Y) for(int X=0;X<64;++X)
    {
        float D=FMath::Sqrt(FMath::Square(X-31.5f)+FMath::Square(Y-31.5f));
        Pixels.Emplace(255,255,255,uint8(255.f*FMath::Clamp((32.f-D)*.46f,0.f,1.f)));
    }
    CornerMask=UTexture2D::CreateTransient(64,64,PF_B8G8R8A8,NAME_None,
        TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor)));
    CornerMask->Filter=TF_Bilinear;
    CornerMask->AddressX=CornerMask->AddressY=TA_Clamp;
    CornerMask->NeverStream=true;
    CornerMask->UpdateResource();
}
auto Round=[&](float X,float Y,float A,float B,float Radius,FLinearColor C)
{
    if(A<=0 || B<=0 || C.A<=.001f) return;
    const float R=FMath::Min(Radius,FMath::Min(A,B)*.5f);
    if(R<1) {Rect(X,Y,A,B,C);return;}
    float XX[]={X,X+R,X+A-R,X+A},YY[]={Y,Y+R,Y+B-R,Y+B};
    const float UV[]={0,.49f,.51f,1};
    for(int J=0;J<3;J++) for(int I=0;I<3;I++)
    {
        float AX=FMath::RoundToFloat(XX[I]*S),AY=FMath::RoundToFloat(YY[J]*S);
        float BW=FMath::RoundToFloat(XX[I+1]*S)-AX,BH=FMath::RoundToFloat(YY[J+1]*S)-AY;
        if(BW>0 && BH>0) DrawTexture(CornerMask,AX,AY,BW,BH,UV[I],UV[J],UV[I+1]-UV[I],UV[J+1]-UV[J],C);
    }
};
auto Dot=[&](float X,float Y,float R,FLinearColor C)
{
    DrawTexture(CornerMask,(X-R)*S,(Y-R)*S,2*R*S,2*R*S,0,0,1,1,C);
};
auto Panel=[&](float X,float Y,float A,float B,float Alpha=1.f)
{
    Round(X,Y+2,A,B,12,FLinearColor(0,0,0,.15f*Alpha));
    Round(X,Y,A,B,12,Fade(Navy,Alpha));
};
auto Dialog=[&](float X,float Y,float A,float B)
{
    Rect(0,0,Width,Height,FLinearColor(.002,.005,.008,.55));
    Round(X-4,Y+5,A+8,B+3,22,FLinearColor(0,0,0,.19));
    Round(X-1,Y-1,A+2,B+2,19,Rule);
    Round(X,Y,A,B,18,Surface);
};
auto Stroke=[&](float X,float Y,float X2,float Y2,float Weight,FLinearColor C)
{
    DrawLine(X*S,Y*S,X2*S,Y2*S,C,FMath::Max(1.f,Weight*S));
};
// Rasterize Roboto at the actual display resolution. Never enlarge a bitmap
// glyph from the engine's legacy fixed-size HUD font.
struct FLabel : FCanvasTextStringViewItem
{
    using FCanvasTextStringViewItem::FCanvasTextStringViewItem;
    using FCanvasTextStringViewItem::GetTextSize;
};
auto Face=[&](float Size,bool Bold)
{
    static FName RegularName(TEXT("Regular")),BoldName(TEXT("Bold"));
    return FSlateFontInfo(GEngine->GetLargeFont(),FMath::Max(7.f,Size*S*.623f),Bold?BoldName:RegularName);
};
auto Measure=[&](const FString& Str,float Size,bool Bold=false)
{
    FLabel Label(FVector2D::ZeroVector,FStringView(Str),Face(Size,Bold),White);
    return Label.GetTextSize(1.f)/S;
};
auto Text=[&](const FString& Str,float X,float Y,float Size,FLinearColor C,bool Center=false,bool Bold=false)
{
    if(Str.IsEmpty() || C.A<.01f) return;
    FLabel Label(FVector2D(FMath::RoundToFloat(X*S),FMath::RoundToFloat((Y+Size*.5f)*S)),
        FStringView(Str),Face(Size,Bold),C);
    Label.bCentreX=Center;
    Label.bCentreY=true;
    Canvas->DrawItem(Label);
};
auto EndText=[&](const FString& Str,float X,float Y,float Size,FLinearColor C,bool Bold=false)
{
    Text(Str,X-Measure(Str,Size,Bold).X,Y,Size,C,false,Bold);
};
auto WrapText=[&](const FString& Str,float MaxW,float Size)
{
    TArray<FString> Lines,Words;
    Str.ParseIntoArrayWS(Words);
    FString Row;
    for(const FString& Word:Words)
    {
        const FString Next=Row.IsEmpty()?Word:Row+TEXT(" ")+Word;
        if(!Row.IsEmpty() && Measure(Next,Size).X>MaxW) {Lines.Add(Row);Row=Word;}
        else Row=Next;
    }
    if(!Row.IsEmpty()) Lines.Add(Row);
    return Lines;
};
auto Keycap=[&](const FString& Key,float X,float Y,bool Highlight=false,float Alpha=1.f)
{
    float A=FMath::Max(26.f,float(Measure(Key,15,true).X)+15.f);
    Round(X,Y,A,25,6,Fade(Highlight?Green:FLinearColor(.103,.128,.143,.95),Alpha));
    Text(Key,X+A*.5f,Y+5,15,Fade(Highlight?Ink:White,Alpha),true,true);
    return A;
};
auto HintKey=[&](const FString& Key,const FString& Action,float X,float Y,float Alpha=1.f)
{
    float Next=X+Keycap(Key,X,Y,false,Alpha)+8;
    Text(Action,Next,Y+4,17,Fade(White,Alpha));
    return Next+Measure(Action,17).X+20;
};
auto Notice=[&](const FString& Msg,float BaseY,float Alpha=1.f,float Size=18.f)
{
    auto Rows=WrapText(Msg,550,Size);
    float A=0;
    for(const FString& Row:Rows) A=FMath::Max(A,float(Measure(Row,Size).X));
    const float B=20+Rows.Num()*(Size+4);
    Panel(Mid-A*.5f-19,BaseY-B,A+38,B,Alpha);
    for(int I=0;I<Rows.Num();I++) Text(Rows[I],Mid,BaseY-B+12+I*(Size+4),Size,Fade(White,Alpha),true);
    return BaseY-B-10;
};
auto PromptBox=[&](const FString& Key,const FString& Action,float BaseY,float Progress=-1.f)
{
    float KeyW=FMath::Max(26.f,float(Measure(Key,15,true).X)+15.f);
    float A=KeyW+float(Measure(Action,19,true).X)+42;
    float X=Mid-A*.5f,Y=BaseY-51;
    Panel(X,Y,A,51);
    Keycap(Key,X+13,Y+13,true);
    Text(Action,X+KeyW+25,Y+16,19,White,false,true);
    if(Progress>=0)
    {
        Round(X+12,Y+46,A-24,3,1.5,Rule);
        Round(X+12,Y+46,(A-24)*Progress,3,1.5,Green);
    }
    return Y-10;
};
auto Chev=[&](float X,float Y,float D,float R,FLinearColor C)
{
    Stroke(X-D*R*.38f,Y-R,X+D*R*.55f,Y,1.8,C);
    Stroke(X+D*R*.55f,Y,X-D*R*.38f,Y+R,1.8,C);
};
auto Pointer=[&](float X,float Y,double Degrees,float R,FLinearColor C)
{
    double A=FMath::DegreesToRadians(Degrees);
    auto At=[&](double Side,double Along)
    {
        return FVector2D(X+R*(Side*cos(A)+Along*sin(A)),Y+R*(Side*sin(A)-Along*cos(A)));
    };
    auto Tip=At(0,1),Tail=At(0,-.28);
    for(double Sign:{-1.,1.})
    {
        auto Side=At(.69*Sign,-.72);
        Stroke(Side.X,Side.Y,Tip.X,Tip.Y,2.2,C);
        Stroke(Side.X,Side.Y,Tail.X,Tail.Y,2.2,C);
    }
};
float CursorX=0,CursorY=0;
const bool Cursor=(W->Front.Open() || W->Garage || W->CityMap || W->Shops.Active() || W->IsBlockingModal()) && PlayerOwner->GetMousePosition(CursorX,CursorY);
auto Hit=[&](float X,float Y,float A,float B,EMenuPick PickAction,int Index=-1)
{
    FBox2D Box(FVector2D(X*S,Y*S),FVector2D((X+A)*S,(Y+B)*S));
    Targets.Add({Box,PickAction,Index});
    return Cursor && Box.IsInside(FVector2D(CursorX,CursorY));
};
auto CloseButton=[&](float X,float Y)
{
    bool Over=Hit(X,Y,38,38,EMenuPick::Close);
    Round(X,Y,38,38,10,Over?Rule:Well);
    Stroke(X+13,Y+13,X+25,Y+25,1.8,White);
    Stroke(X+25,Y+13,X+13,Y+25,1.8,White);
};
