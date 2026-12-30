// Shared by the route preview and the pinned walking guide in ASurveyHUD.
// The coloured line describes the street network. The last leg ends at
// the waiting area behind the shelter, part way along the block.
const int StopIndex=W->RouteChoice;
const int StopId=W->MapStop();
const auto Hub=Roads::StopNode(StopId);
const auto AccessPoint=Roads::StopAccess(StopId,W->RouteKind);
const FVector Waiting(AccessPoint.X,AccessPoint.Y,0.);
auto Destination=[&](int K)->FString
{
    if(W->RouteKind==0) return FString::Printf(TEXT("%s    %s"),Districts::BusLines[K],Districts::Stops[StopId]);
    if(W->RouteKind==1) return FString(TEXT("Taxi   /   "))+Districts::Stops[StopId];
    const TCHAR* Kind=K==2?TEXT("LOADING"):TEXT("PARKING");
    return FString::Printf(TEXT("%s    /    %s"),Kind,Districts::Names[K]);
};
const FLinearColor Live(.30f,.65f,.98f);
const auto* Vehicle=W->Motion && W->FreeRoam?&W->Motion->Service(StopIndex,W->RouteKind):nullptr;
auto ServiceState=[&](const Street::Car& C)->const TCHAR*
{
    if(W->RouteKind==2) return C.AtCurb()?TEXT("Occupied"):TEXT("Open");
    int Selected=C.Service%Roads::HubCount+(W->ReturnStop?Roads::HubCount:0);
    if(C.AtCurb() && C.Terminal()==Selected) return C.Dwell>1?TEXT("At curb"):TEXT("Departing");
    if(Street::Until(C,Selected)<6800.) return TEXT("Approaching");
    return TEXT("En route");
};
const auto& Path=W->StopRoute;
auto Junction=[](int Id)
{
    auto A=Roads::FromIndex(Id);
    return FVector(A.X(),A.Y(),0.);
};
int Entry=Path.Join(Here.X,Here.Y);
const FVector ToEntry=Junction(Entry)-Here;
if(Path.Next[Entry]>=0 && FMath::Max(FMath::Abs(ToEntry.X),FMath::Abs(ToEntry.Y))<=1360.)
    Entry=Path.Next[Entry];
const bool OnFinalBlock=Here.X>=Hub.X()-1300 && Here.X<=Hub.X()+CityPlan::Pitch-1300
    && FMath::Abs(Here.Y-Hub.Y())<=1450;
// Follow the open strip between the shelter posts and shopfronts.
// Approach it from the closer marked crossing if on the opposite pavement.
FVector Aim=OnFinalBlock?Waiting:Junction(Entry);
if(OnFinalBlock && FMath::Abs(Here.Y-Waiting.Y)>240.)
{
    const double Crossing=Hub.X()+(Here.X<Hub.X()+4000?1120.:6880.);
    Aim=FVector(Crossing,FMath::Abs(Here.X-Crossing)>130.?Here.Y:Waiting.Y,0.);
}
if(W->CityMap)
{
    const float L=Mid-546,T=Height*.5f-342,Right=L+1092;
    const float Atlas=L+439,AtlasW=626,AtlasY=T+93;
    const bool Race=W->Circuit>=0,Routing=W->FreeRoam && !Race;
    const bool CanTravel=W->Driven<0;
    Dialog(L,T,1092,684);
    Text(TEXT("City map"),L+30,T+25,34,White,false,true);
    if(Routing)
    {
        auto Activity=[&](float X,float A,EMenuPick Action,const TCHAR* Key,const TCHAR* Label,bool LiveNow)
        {
            const bool Over=Hit(L+X,T+22,A,42,Action);
            Round(L+X,T+22,A,42,10,Over?Chosen:Well);
            Keycap(Key,L+X+9,T+30,Over);
            Text(Label,L+X+45,T+34,18,Green,false,true);
            if(LiveNow) Dot(L+X+A-14,T+43,3.6,Gold);
        };
        Activity(194,163,EMenuPick::Directory,TEXT("D"),TEXT("Deliveries"),W->Shops.Book.Parcel>=0);
        if(CanTravel)
        {
            Activity(368,156,EMenuPick::PhotoWalk,TEXT("C"),TEXT("Photo walk"),false);
            Activity(535,130,EMenuPick::Gallery,TEXT("G"),TEXT("Gallery"),W->Showing());
            Activity(676,161,EMenuPick::Football,TEXT("W"),TEXT("Willow Five"),FWillowMatch::Evening(*W));
        }
    }
    const FString AreaName=Districts::Names[Districts::Zone(Here)];
    Dot(Right-111-Measure(AreaName,18).X,T+44,4,Gold);
    EndText(AreaName,Right-97,T+35,18,Muted);
    CloseButton(Right-65,T+25);
    Rect(L+27,T+76,1038,1,Rule);
    const TCHAR* Services[]={TEXT("Bus"),TEXT("Taxi"),TEXT("Parking")};
    const TCHAR* Landmarks[]={TEXT("Lantern Arcade"),TEXT("Exchange Square"),TEXT("Freight Yard 09"),TEXT("Lantern Quay"),TEXT("Willow Green")};
    if(Routing)
    {
        Round(L+26,T+94,389,46,10,Well);
        for(int K=0;K<3;++K)
        {
            float X=L+30+127*K;
            bool Hot=Hit(X,T+98,127,38,EMenuPick::Service,K);
            if(W->RouteKind==K || Hot) Round(X,T+98,127,38,7,W->RouteKind==K?Chosen:Hover);
            Text(Services[K],X+63,T+108,18,W->RouteKind==K?Green:Muted,true,W->RouteKind==K);
        }
    }
    else Text(Race?TEXT("Active circuit"):TEXT("Fast travel"),L+30,T+107,23,White,false,true);
    if(Race)
    {
        Text(W->RaceName,L+30,T+177,29,Green,false,true);
        Text(W->Gate?FString::Printf(TEXT("Checkpoint %d of %d"),W->Gate,W->Gates.Num()):FString(TEXT("Drive to the start")),L+30,T+224,21,White);
        Text(FString::Printf(TEXT("Next marker     %.0f m"),FVector::Dist2D(Here,W->GatePoint())*.01),L+30,T+265,18,Muted);
        Rect(L+30,T+318,367,1,Rule);
        Text(TEXT("Current time"),L+30,T+351,18,Muted);
        EndText(FString::Printf(TEXT("%.2f s"),W->RaceTime),L+397,T+348,21,White);
        Text(TEXT("Personal best"),L+30,T+397,18,Muted);
        EndText(W->BestLap>0?FString::Printf(TEXT("%.2f s"),W->BestLap):FString(TEXT("—")),L+397,T+394,21,White);
        Text(TEXT("Finish or cancel the circuit to pin a route."),L+30,T+550,17,Muted);
    }
    else
    {
        for(int K=0;K<Roads::HubCount;++K)
        {
            const bool Selected=Routing && StopIndex==K;
            const float Y=T+154+K*71;
            bool Hot=Hit(L+26,Y,389,66,Routing?EMenuPick::District:EMenuPick::Number,K);
            if(Selected || Hot) Round(L+26,Y,389,66,10,Selected?Chosen:Hover);
            else if(K<4 && (!Routing || StopIndex!=K+1)) Rect(L+76,Y+68,323,1,Rule);
            if(CanTravel)
            {
                bool TravelHot=Hit(L+31,Y+9,40,48,EMenuPick::Number,K);
                Keycap(FString::FromInt(K+1),L+39,Y+20,TravelHot || Selected);
            }
            else
            {
                Dot(L+52,Y+33,12,Selected?Green:Rule);
                Text(FString::FromInt(K+1),L+52,Y+25,16,Selected?Ink:White,true,true);
            }
            Text(Districts::Names[K],L+80,Y+10,21,White,false,true);
            auto Stop=K==0 && !W->FreeRoam?Bay::Start:Districts::Stop(K);
            FString Sub=K==0 && !W->FreeRoam?TEXT("Canal Avenue"):Landmarks[K];
            if(Routing)
            {
                const int Id=K+(W->RouteKind<2 && W->ReturnStop?Roads::HubCount:0);
                const auto Point=Roads::StopAccess(Id,W->RouteKind);
                Stop=FVector(Point.X,Point.Y,0);
                if(W->RouteKind==0) Sub=FString(Districts::BusLines[K])+TEXT("   ·   ")+Districts::Stops[Id];
                else if(W->RouteKind==1) Sub=FString(TEXT("Taxi   ·   "))+Districts::Stops[Id];
                else Sub+=K==2?TEXT("   ·   Loading"):TEXT("   ·   Parking");
            }
            Text(Sub,L+80,Y+38,16,Selected?Green:Muted);
            EndText(FString::Printf(TEXT("%.0f m"),FVector::Dist2D(Here,Stop)*.01),L+400,Y+13,16,Muted);
            if(Vehicle) EndText(ServiceState(W->Motion->Service(K,W->RouteKind)),L+400,Y+38,15,Selected?Green:Muted);
        }
        if(Routing)
        {
            const bool HasPin=W->PinnedStop>=0;
            const float PW=HasPin?232:389;
            bool Hot=Hit(L+26,T+522,PW,45,EMenuPick::Accept);
            Round(L+26,T+522,PW,45,10,Hot?White:Green);
            Text(HasPin?TEXT("Update route"):TEXT("Pin route"),L+26+PW*.5f,T+535,19,Ink,true,true);
            if(HasPin)
            {
                bool ClearHot=Hit(L+268,T+522,147,45,EMenuPick::Clear);
                Round(L+268,T+522,147,45,10,ClearHot?Hover:Well);
                Text(TEXT("Clear pin"),L+342,T+535,18,White,true);
            }
            if(W->RouteKind<2)
            {
                const bool Swap=Hit(L+26,T+575,181,35,EMenuPick::OtherStop);
                Round(L+26,T+575,181,35,8,Swap?Hover:Well);
                HintKey(TEXT("Tab"),TEXT("Other stop"),L+36,T+580);
                if(CanTravel)
                {
                    const bool Visit=Hit(L+215,T+575,200,35,EMenuPick::VisitStop);
                    Round(L+215,T+575,200,35,8,Visit?Chosen:Well);
                    HintKey(TEXT("Space"),TEXT("Visit curb"),L+225,T+580);
                }
            }
            else Text(TEXT("Up / Down   District       Left / Right   Service"),L+30,T+584,16,Muted);
        }
        else Text(TEXT("Choose a district to travel there."),L+32,T+525,18,Muted);
    }
    Rect(L+26,T+616,389,1,Rule);
    if(CanTravel) HintKey(TEXT("1–5"),TEXT("Travel"),L+29,T+635);
    else Text(TEXT("Exit car to travel"),L+30,T+639,16,Muted);
    if(Routing) HintKey(TEXT("Enter"),TEXT("Pin"),L+163,T+635);
    HintKey(TEXT("Esc"),TEXT("Close"),L+306,T+635);

    // North-up view of the actual road graph. Local streets recede behind
    // arterials and the route. Water and park footprints use the city plan.
    const float Scale=.00245f;
    const float CX=Atlas+AtlasW*.5f,CY=AtlasY+258;
    auto MapX=[&](double East){return float(CX+East*Scale);};
    auto MapY=[&](double North){return float(CY-North*Scale);};
    auto Segment=[&](FVector A,FVector B,FLinearColor C,float Weight){
        Stroke(MapX(A.Y),MapY(A.X),MapX(B.Y),MapY(B.X),Weight,C);
    };
    Round(Atlas,AtlasY,AtlasW,525,13,FLinearColor(.016,.024,.031));
    const FLinearColor Water(.019,.087,.123),Park(.021,.088,.065);
    for(int I=-12;I<12;I++) for(int J=-12;J<12;J++)
    {
        auto Use=CityPlan::Reserve(I,J);
        if(Use==CityPlan::Use::Inlet) continue;
        float X=MapX(CityPlan::East(J)),Y=MapY(CityPlan::North(I));
        if(Use==CityPlan::Use::Park || Use==CityPlan::Use::Plaza)
            Rect(X-8,Y-8,16,16,Park);
        else if(Use!=CityPlan::Use::Quay)
        {
            // Break up the regular street lattice with understated block interiors.
            const int Seed=(I+12)*17+(J+12)*19;
            const float Shade=.024f+.002f*(Seed%5);
            const FLinearColor Block(Shade,Shade*1.37f,Shade*1.69f);
            const float Split=Seed%6+4;
            if(Seed%3==0)
            {
                Rect(X-7.5f,Y-7.5f,15,Split,Block);
                Rect(X-7.5f,Y+Split-5.5f,9,13-Split,Block);
                Rect(X+3.5f,Y+Split-5.5f,4,13-Split,Block);
            }
            else if(Seed%3==1)
            {
                Rect(X-7.5f,Y-7.5f,Split,15,Block);
                Rect(X+Split-5.5f,Y-7.5f,13-Split,12,Block);
            }
            else Rect(X-7.5f,Y-7.5f,15,15,Block);
        }
    }
    Rect(MapX(-Southbank::HalfLength),MapY(Southbank::NorthLip),
        2*Southbank::HalfLength*Scale,2*Southbank::Bank*Scale,Water);
    for(int Id=0;Id<Roads::Count;Id++)
    {
        auto Node=Roads::FromIndex(Id);
        for(int D=0;D<2;D++)
        {
            if(!Roads::Link(Node,D,true)) continue;
            auto Kind=Roads::Class(Node,D);
            bool Main=Kind==CityPlan::Road::Arterial,Local=Kind==CityPlan::Road::Local;
            const FLinearColor Tint=Main?FLinearColor(.128,.168,.195):Local?FLinearColor(.041,.060,.074):FLinearColor(.073,.103,.12);
            Segment(Junction(Id),Junction(Node.Next(D).Index()),Tint,Main?2.6f:Local?1.1f:1.7f);
        }
    }
    if(Race)
    {
        for(int I=0;I<W->Gates.Num();I++) Segment(W->GatePoint(I),W->GatePoint(I+1),Green,4);
        auto Goal=W->GatePoint();
        Dot(MapX(Goal.Y),MapY(Goal.X),7,Ink);
        Dot(MapX(Goal.Y),MapY(Goal.X),4.5,Green);
    }
    else
    {
        if(Routing)
        {
            auto RouteLine=[&](FVector A,FVector B)
            {
                if(FVector::DistSquared2D(A,B)<1.) return;
                Segment(A,B,Green,3.6f);
                Dot(MapX(B.Y),MapY(B.X),1.9,Green);
            };
            if(!OnFinalBlock)
            {
                int Id=Entry;
                auto A=Junction(Id);
                bool NS=FMath::Abs(A.Y-Here.Y)<FMath::Abs(A.X-Here.X);
                if(FMath::Min(FMath::Abs(A.Y-Here.Y),FMath::Abs(A.X-Here.X))<=1500.)
                    RouteLine(NS?FVector(Here.X,A.Y,0):FVector(A.X,Here.Y,0),A);
                while(Path.Next[Id]>=0)
                {
                    int Next=Path.Next[Id];
                    if(Next==Hub.Index() && Id==Hub.Next(0).Index()) break;
                    RouteLine(Junction(Id),Junction(Next));
                    Id=Next;
                }
                RouteLine(Junction(Id),Waiting);
            }
            else RouteLine(Here,Waiting);
            if(W->RouteKind<2)
            {
                const auto Other=Roads::StopAccess(Roads::Opposite(StopId),W->RouteKind);
                const auto P=FVector(Other.X,Other.Y,0.);
                Dot(MapX(P.Y),MapY(P.X),7,Ink);
                Dot(MapX(P.Y),MapY(P.X),4.5,Live);
                const FString To=FString(TEXT("To "))+Districts::Stops[Roads::Opposite(StopId)];
                Round(Atlas+15,AtlasY+15,Measure(To,18,true).X+61,37,8,Navy);
                Pointer(Atlas+36,AtlasY+34,W->ReturnStop?-90:90,7,Live);
                Text(To,Atlas+54,AtlasY+24,18,White,false,true);
            }
            Dot(MapX(Waiting.Y),MapY(Waiting.X),9,Green);
            Dot(MapX(Waiting.Y),MapY(Waiting.X),5,Ink);
        }
        // Try several label anchors. Keep names clear of the player, all
        // district dots and previously placed labels at every viewport scale.
        TArray<FBox2D,TInlineAllocator<12>> Taken;
        auto Anchor=[&](int K)
        {
            FVector P=K==0 && !W->FreeRoam?Bay::Start:Districts::Stop(K);
            return Routing && K==StopIndex?Waiting:P;
        };
        auto Reserve=[&](float X,float Y,float R)
        {
            Taken.Emplace(FVector2D(X-R,Y-R),FVector2D(X+R,Y+R));
        };
        Reserve(MapX(Here.Y),MapY(Here.X),16);
        if(Vehicle && W->RouteKind!=2) Reserve(MapX(Vehicle->Y()),MapY(Vehicle->X()),10);
        for(int K=0;K<Roads::HubCount;K++) Reserve(MapX(Anchor(K).Y),MapY(Anchor(K).X),10);
        for(int K=0;K<Roads::HubCount;K++)
        {
            bool Selected=Routing && K==StopIndex;
            const FVector P=Anchor(K);
            const float AX=MapX(P.Y),AY=MapY(P.X);
            const float A=Measure(Districts::Names[K],16,true).X+42;
            float X=AX,Y=AY;
            float Side=K==0?1.f:-1.f;
            bool Placed=false;
            for(float Step:{33.f,76.f,119.f})
            {
                for(float Shift:{0.f,-.36f,.36f}) for(float Sign:{Side,-Side})
                {
                    if(Placed) break;
                    X=FMath::Clamp(AX+A*(Shift-.5f),Atlas+10,Atlas+AtlasW-A-10);
                    Y=AY-15.5f+Sign*Step;
                    if(Y<AtlasY+7 || Y>AtlasY+486) continue;
                    FBox2D Proposed(FVector2D(X-5,Y-4),FVector2D(X+A+5,Y+35));
                    if(Taken.ContainsByPredicate([&](const FBox2D& B){return B.Intersect(Proposed);})) continue;
                    Taken.Add(Proposed);
                    Placed=true;
                }
                if(Placed) break;
            }
            if(!Placed) continue;
            if(FMath::Abs(Y+15.5f-AY)>39.f)
                Stroke(AX,AY,FMath::Clamp(AX,X+6,X+A-6),Y+15,1,Selected?Green:Muted);
            bool Hot=Hit(X,Y,A,31,Routing?EMenuPick::District:EMenuPick::Number,K);
            if(!Selected) Dot(AX,AY,4,Muted);
            Round(X-1,Y-1,A+2,33,9,Selected?Green:Hot?White:Rule);
            Round(X,Y,A,31,8,Selected?Green:Hot?Hover:Surface);
            Text(FString::FromInt(K+1),X+15,Y+7,16,Selected?Ink:Green,true,true);
            Text(Districts::Names[K],X+30,Y+7,16,Selected?Ink:White,false,true);
        }
        if(Vehicle && W->RouteKind!=2)
        {
            float X=MapX(Vehicle->Y()),Y=MapY(Vehicle->X());
            Dot(X,Y,9,Ink);
            Pointer(X,Y,FMath::RadiansToDegrees(FMath::Atan2(Vehicle->Body.FY,Vehicle->Body.FX)),6,Live);
        }
    }
    if(Routing && W->Shops.Target()>=0)
    {
        const int Goal=W->Shops.Target();
        const FVector P=W->Shops.Approach[Goal];
        const float X=MapX(P.Y),Y=MapY(P.X);
        Dot(X,Y,8,Ink); Dot(X,Y,5,Gold);
        FString Drop=FString::Printf(TEXT("%s   ·   %d %s"),
            W->Shops.Book.Parcel>=0?TEXT("Deliver"):TEXT("Visit"),
            Local::Doors[Goal].Number(),Local::Stores[Goal].Shop);
        const float A=Measure(Drop,17,true).X+43;
        Round(Atlas+AtlasW-A-16,AtlasY+475,A,37,8,Navy);
        Dot(Atlas+AtlasW-A,AtlasY+494,4,Gold);
        Text(Drop,Atlas+AtlasW-A+11,AtlasY+485,17,White,false,true);
    }
    const float PX=MapX(Here.Y),PY=MapY(Here.X);
    Dot(PX,PY,16,Fade(Gold,.15));
    Dot(PX,PY,11,Ink);
    Pointer(PX,PY,W->GetControlRotation().Yaw,7.5f,Gold);
    Pointer(Atlas+AtlasW-29,AtlasY+28,0,8,White);
    Text(TEXT("N"),Atlas+AtlasW-29,AtlasY+42,15,Muted,true,true);
    float BarX=Atlas+18,BarY=AtlasY+499;
    Rect(BarX,BarY,20000*Scale,1.5,Muted);
    for(float I:{0.f,20000.f}) Rect(BarX+I*Scale,BarY-4,1,5,Muted);
    Text(TEXT("200 m"),BarX,BarY-25,14,Muted);
    Pointer(Atlas+28,T+647,0,7,Gold);
    Text(TEXT("You"),Atlas+47,T+638,17,Muted);
    if(W->FreeRoam)
    {
        Round(Atlas+154,T+645,24,3,1.5,Green);
        Text(Race?TEXT("Circuit"):TEXT("Walking route"),Atlas+190,T+638,17,Muted);
    }
    if(Routing && Vehicle && W->RouteKind!=2)
    {
        Pointer(Atlas+443,T+647,40,7,Live);
        Text(W->RouteKind?TEXT("Live taxi"):TEXT("Live bus"),Atlas+463,T+638,17,Muted);
    }
    return;
}
if(W->FreeRoam && W->PinnedStop>=0)
{
    const FVector Delta=Aim-Here;
    const double Angle=FRotator::NormalizeAxis(Delta.Rotation().Yaw-W->GetControlRotation().Yaw);
    const TCHAR* Turn=FMath::Abs(Angle)<40.?TEXT("Ahead"):FMath::Abs(Angle)>140.?TEXT("Behind"):
        Angle<0.?TEXT("Left"):TEXT("Right");
    const float X=Width-329;
    Panel(X,28,301,72);
    Pointer(X+28,64,Angle,11,Green);
    Text(Destination(StopIndex),X+55,41,16,Muted);
    if(FVector::Dist2D(Here,Waiting)<450.)
        Text(Vehicle?FString::Printf(TEXT("Arrived   ·   %s"),ServiceState(*Vehicle)):FString(TEXT("Arrived")),X+55,65,20,Green,false,true);
    else Text(FString::Printf(TEXT("%s   ·   %.0f m"),Turn,Delta.Size2D()*.01),X+55,65,20,White,false,true);
}
