// Swap only the active car. Each cut piece uses the parked car's actual
// paint, wetness, plate, lamps and tyre rotation. The car keeps its normal
// traffic footprint throughout the interaction.
bool ASurveyWalker::BeginSeat(int Index,bool Entering)
{
    auto& V=Motion->AtCurb[Index];
    const auto& Spec=Fleet::Models[V.Model];
    const FVector Right=SideOf(V.Forward);
    FSeatMotion Move;
    Move.Index=Index;
    Move.Model=V.Model;
    Move.Entering=Entering;
    Move.Phase=Entering?0.:1.;
    Move.Car=V.Body->GetComponentTransform();
    Move.FromView=Entering?GetControlRotation().GetNormalized():FRotator(-5,V.Forward.Rotation().Yaw,0);
    Move.FromArm=Entering && CameraDistance>0?CameraDistance:FollowLength;
    auto Clear=[&](FVector P)
    {
        return !Blocked(P) && (!Pedestrians || !Pedestrians->InPath(P,V.Forward,11,11));
    };
    // Prefer the side the walker is standing on. From a bumper, walk
    // around the corner instead of taking a diagonal through the engine.
    const FVector Local=Move.Car.InverseTransformPosition(GetActorLocation());
    const int First=Entering && Local.Y>0?1:-1;
    bool Found=false;
    for(int S:{First,-First})
    {
        Move.Side=S;
        Move.Route.Reset();
        FVector Goal=Move.Car.TransformPosition(Move.Stance());
        if(!Clear(Goal)) continue;
        bool Free=true;
        for(double T:{.24,.31,.40,.53})
        {
            Move.Phase=T;
            FVector Edge=Move.DoorPoint({Move.Fit().Rear,S*Move.Fit().Width,0});
            Edge.Y+=S*12.;
            if(!Clear(Move.Car.TransformPosition(Edge)) || !Clear(Move.Car.TransformPosition(Move.Root())))
                Free=false;
        }
        Move.Phase=Entering?0.:1.;
        if(!Free) continue;
        if(Entering)
        {
            if(Local.Y*S<Spec.HalfWidth+30.)
            {
                if(FMath::Abs(Local.X)<Spec.HalfLength+29.) continue;
                FVector Corner=V.Position+V.Forward*(FMath::Sign(Local.X)*(Spec.HalfLength+51.))+
                    Right*(S*(Spec.HalfWidth+60.));
                Move.Route.Add(Corner);
            }
            Move.Route.Add(Goal);
            FVector From=GetActorLocation();
            for(FVector To:Move.Route)
            {
                int N=FMath::CeilToInt(FVector::Dist2D(From,To)/14.);
                for(int I=1;I<=N;++I) if(!Clear(FMath::Lerp(From,To,double(I)/N))) {Free=false;break;}
                From=To;
            }
        }
        if(Free) {Found=true;break;}
    }
    if(!Found) return false;
    static const TCHAR* Pieces[]={TEXT("Cabin"),TEXT("Left"),TEXT("Right")};
    for(int I=0;I<3;++I)
    {
        FString Name=FString::Printf(TEXT("SM_%s_%s"),UTF8_TO_TCHAR(Spec.Name),Pieces[I]);
        FString Path=TEXT("/Game/DistrictFleet/Access/")+Name+TEXT(".")+Name;
        auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path);
        if(!Asset) return false;
        auto*& Part=CabinParts[I];
        if(!Part)
        {
            Part=NewObject<UStaticMeshComponent>(this);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetVisibility(false);
            Part->RegisterComponent();
        }
        Part->SetStaticMesh(Asset);
        Part->SetMaterial(0,V.Paint);
        Part->SetWorldTransform(Move.Car);
    }
    Seat=Move;
    PivotTurn={};
    NearbyCar=-1;
    VelocityXY=FVector::ZeroVector;
    Speed=Steering=0;
    JumpZ=JumpSpeed=0;
    Boosting=LookBack=bScanning=bFlashlightOn=false;
    UpdateFlashlight();
    if(!Entering) Motion->DriverEffects(Index,0,true,false);
    else {Orbit=0.;ChasePitch=-13.;}
    SetStatusHint(TEXT(""),0);
    return true;
}

void ASurveyWalker::RestoreBody()
{
    if(!Seat.Active()) return;
    auto& V=Motion->AtCurb[Seat.Index];
    V.Body->SetVisibility(true);
    V.Paint->SetScalarParameterValue(TEXT("Occupied"),Driven>=0?1.f:0.f);
    for(auto* Part:CabinParts) Part->SetVisibility(false);
    Seat=FSeatMotion{};
}

void ASurveyWalker::SeatTick(float Dt,bool Reverse)
{
    auto& V=Motion->AtCurb[Seat.Index];
    const double Yaw=V.Forward.Rotation().Yaw;
    if(!Seat.Route.IsEmpty())
    {
        if(PivotTurn.Active() && !Reverse)
        {
            PivotTurn.Time+=Dt;
            FootYaw=PivotTurn.Facing();
            UpdateAvatar(Dt);
            NearbyCar=-1;
            if(PivotTurn.Progress()>=1.) {PivotTurn={};Seat.Route.Reset();}
            return;
        }
        FVector Before=GetActorLocation(),Target=Seat.Route[0];
        const double Gap=FVector::Dist2D(Before,Target);
        const int N=FMath::Max(1,FMath::CeilToInt(Dt*305./12.));
        FVector Next=Before;
        for(int I=0;I<N;++I)
        {
            FVector Delta=Target-Next;
            Next+=Delta.GetSafeNormal2D()*FMath::Min(Delta.Size2D(),Dt*305./N);
            Next.Z=ActiveGround(Next);
            if(Reverse || Blocked(Next) || Pedestrians->InPath(Next,V.Forward,9,9))
            {
                PivotTurn={};
                RestoreBody();
                UpdateAvatar(0);
                if(!Reverse) SetStatusHint(TEXT("Path to door blocked."),1.4f);
                return;
            }
        }
        Travel+=FVector::Dist2D(Next,Before);
        SetActorLocation(Next);
        UpdateAvatar(Dt,Next-Before);
        NearbyCar=-1;
        if(Gap<=Dt*305.+.01)
        {
            if(Seat.Route.Num()==1)
            {
                // Finish facing the handle before reaching. The planted turn
                // uses the same pair of boot targets as normal locomotion.
                const double Arc=FRotator::NormalizeAxis(Yaw+Seat.Yaw()-FootYaw);
                if(!PivotTurn.Active() && FMath::Abs(Arc)>9.) PivotTurn={FootYaw,Arc,0};
                if(PivotTurn.Active()) return;
            }
            Seat.Route.RemoveAt(0);
        }
        return;
    }
    if(Reverse) Seat.Entering=!Seat.Entering;
    const double WasOpen=Seat.Open();
    Seat.Phase=FMath::Clamp(Seat.Phase+(Seat.Entering?Dt:-Dt)/Seat.Duration(),0.,1.);
    if(WasOpen<=.025 && Seat.Open()>.025) PlayCue(EMissionCue::DoorLatch);
    if(WasOpen>.025 && Seat.Open()<=.025) PlayCue(EMissionCue::DoorClose);
    // If traffic reaches the kerb before the player has swung out, close
    // the door and remain in the car. Never deposit a pawn in an obstacle.
    const FVector Landing=Seat.Car.TransformPosition(Seat.Stance());
    if(!Seat.Entering && (Blocked(Landing) || Pedestrians->InPath(Landing,V.Forward,10,10)))
    {
        Seat.Entering=true;
        SetStatusHint(TEXT("Door obstructed."),1.5f);
    }
    if(Seat.Phase>=1. && Seat.Entering)
    {
        int Index=Seat.Index;
        RestoreBody();
        StartDriving(Index);
        return;
    }
    if(Seat.Phase<=0 && !Seat.Entering)
    {
        const double Facing=Yaw+Seat.Yaw();
        const auto Aim=Seat.FromView;
        RestoreBody();
        Park();
        FVector P=Landing;
        P.Z=ActiveGround(P);
        SetActorLocation(P);
        Controller->SetControlRotation(Aim);
        FootYaw=Facing;
        UpdateAvatar(0);
        return;
    }
    V.Body->SetVisibility(false);
    V.Paint->SetScalarParameterValue(TEXT("Occupied"),0.f);
    for(auto* Part:CabinParts) if(!Part->IsVisible()) Part->SetVisibility(true);
    const FVector Pivot=Seat.Pivot();
    FTransform Swing(Seat.Swing(),Pivot-Seat.Swing().RotateVector(Pivot));
    CabinParts[Seat.Side<0?1:2]->SetWorldTransform(Swing*Seat.Car);
    FVector P=Seat.Car.TransformPosition(Seat.Root());
    SetActorLocation(P);
    Motion->AddCrosser(Landing);
    Pedestrians->Board(Seat,Dt);
}

void ASurveyWalker::SeatCamera(FMinimalViewInfo& Out)
{
    const auto& V=Motion->AtCurb[Seat.Index];
    const double Yaw=V.Forward.Rotation().Yaw;
    const double Walk=1.-Seat.Ease(0.,.20),SeatedBlend=Seat.Ease(.76,1.);
    const double Roof=Fleet::Models[Seat.Model].Height;
    const double FirstPerson=ThirdPerson?0.:Walk;
    const double Height=FMath::Clamp(Seat.Fit().Cushion+60.,108.,164.);
    FVector Focus=Seat.Car.TransformPosition({Seat.Fit().Seat,Seat.Side*Seat.Fit().Width,Height});
    Focus=FMath::Lerp(Focus,GetActorLocation()+FVector(0,0,128),Walk);
    Focus=FMath::Lerp(Focus,V.Position+FVector(0,0,Roof*.86+36.),SeatedBlend);
    FRotator Angle(-13.,Yaw-Seat.Side*57.,0);
    Angle.Yaw+=FRotator::NormalizeAxis(Seat.FromView.Yaw-Angle.Yaw)*Walk;
    Angle.Pitch=FMath::Lerp(Angle.Pitch,FMath::Clamp(Seat.FromView.Pitch-7.,-65.,39.),Walk);
    Angle.Yaw+=FRotator::NormalizeAxis(Yaw+Orbit-Angle.Yaw)*SeatedBlend;
    Angle.Pitch=FMath::Lerp(Angle.Pitch,ChasePitch,SeatedBlend);
    double Radius=FMath::Lerp(316.+(Height-108.)*.77,Seat.FromArm,Walk);
    Radius=FMath::Lerp(Radius,720.+(Roof-139.)*.94,SeatedBlend);
    FVector Arm=-Angle.Vector()*Radius;
    // Only the active vehicle is excluded from the arm sweep.
    TGuardValue<int> Ignore(Driven,Seat.Index);
    for(double D=35;D<Radius;D+=20.)
    {
        FVector P=Focus+Arm*(D/Radius);
        if(StreetBlocked(P,P.Z-12.,P.Z+12.) || (RoadEdge(P)>1190 && StaticBlocked(P)))
        {
            Arm*=FMath::Max(.16,(D-17.)/Radius);
            break;
        }
    }
    Out.Location=Focus+Arm;
    Out.Location.Z=FMath::Max(Out.Location.Z,ActiveGround(Out.Location)+32.);
    if(FirstPerson>0)
    {
        Out.Location=FMath::Lerp(Out.Location,GetActorLocation()+FVector(0,0,174),FirstPerson);
        Angle.Pitch=FMath::Lerp(Angle.Pitch,Seat.FromView.Pitch,FirstPerson);
        if(FirstPerson>.76) Pedestrians->Avatar(false,GetActorLocation(),0,0,false,0);
    }
    Out.Rotation=Angle;
    Out.FOV=76+SeatedBlend*2+FirstPerson*16;
}
