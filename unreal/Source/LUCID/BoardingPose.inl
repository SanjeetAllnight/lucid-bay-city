// Component space uses the car's forward and up axes. The player and
// hinge share one phase, including mid-swing changes of direction.
void FPedestrians::Board(const FSeatMotion& M,float Dt)
{
    if(!Hero) return;
    auto& H=*Hero;
    const auto& D=M.Fit();
    const V Origin=M.Root();
    const double Side=M.Side;
    auto Ease=[&](double A,double B){return M.Ease(A,B);};
    FTransform Base=M.Car;
    Base.SetLocation(M.Car.TransformPosition(Origin));
    H.Mesh->SetWorldTransform(Base);
    H.Time+=Dt;
    H.Blend=H.Run=H.Air=0;
    H.Level=0;
    const double SitWeight=Ease(.54,.745);
    const double Pull=Ease(.01,.135)*(1.-Ease(.41,.51));
    const double Close=Ease(.665,.752)*(1.-Ease(.96,1.));
    const double Duck=Ease(.45,.585)*(1.-Ease(.693,.785));
    const double StepUp=FMath::Max(0.,D.Sill-45.)*Ease(.40,.57);
    const double Yaw=M.Yaw();
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    const double Street=Host->ActiveGround(Base.GetLocation())-Base.GetLocation().Z;
    const double ReachLow=FMath::Clamp(94.-D.Grip,0.,20.);
    const double Height=FMath::Lerp(96.+Street+StepUp-(3.+ReachLow*.67)*Pull,D.Cushion+7.,SitWeight);
    const double Pitch=-2.-(10.+ReachLow*.62)*Pull-32.*Duck-9.*SitWeight-12.*Close;
    const double Twist=Side*(8.*Pull-18.*Close);
    const double Crouch=FMath::Max(0.,Height+81.-D.Top)*Duck;
    const V Hip(0,0,Height-FMath::Min(24.,Crouch));
    FTransform Rig[Bones];
    Rig[Chest]=FTransform(FRotator(Pitch,Yaw+Twist,Side*(Duck*7.+Close*14.)),Hip);
    Rig[Head]=FTransform(FRotator(-2.-17.*Pull-23.*Duck,Yaw-Side*(16.*Pull+10.*Duck)+Side*19.*Close,Side*Duck*8.),
                         Rig[Chest].TransformPosition({2,0,56}));

    for(int J=0;J<2;++J)
    {
        const double S=J?1.:-1.;
        const bool Outer=S==Side;
        const double Move=Outer?Ease(.19,.327):Ease(.285,.414);
        const double Step=Outer?Ease(.417,.546):Ease(.432,.614);
        const double In=Outer?Ease(.635,.79):Ease(.50,.684);
        // Keep the boots on their original patches of road until the
        // weight transfers, then clear the sill one leg at a time.
        V Start=M.Stance()+FRotator(0,-Side*58.,0).RotateVector({5.*S,S*9.6,0});
        V Behind(D.Seat+S*3.,Side*(D.Width+72.)+S*11.,0);
        V Ready(D.Seat+18.,Side*(D.Width+38.)+S*10.,0);
        V Foot=FMath::Lerp(FMath::Lerp(Start,Behind,Move),Ready,Step);
        double Grade=Host->ActiveGround(M.Car.TransformPosition(Foot))-M.Car.TransformPosition(Foot).Z;
        H.FloorDelta[J]=Grade;
        Foot.Z=Grade+9.+8.*(sin(PI*Move)+sin(PI*Step));
        if(!Outer) Foot.Z+=(D.Sill-Grade)*Step;
        else Foot.Z+=StepUp*.45*Step;
        V Well(D.Seat+58.,Side*39.+S*11.,D.Sill+4.);
        Foot=FMath::Lerp(Foot,Well,In)-Origin;
        Foot.Z+=sin(PI*In)*(Outer?D.Sill*.55+11.:10.);
        V Root=Hip+Facing.RotateVector(Y*S*9.);
        V Knee=SolveLimb(Root,Foot,Facing.RotateVector(X)+Y*(S*.11)+Z*SitWeight,44.,44.);
        Rig[LThigh+J]=FTransform(FQuat::FindBetweenNormals(-Z,(Knee-Root).GetSafeNormal()),Root);
        Rig[LShin+J]=FTransform(FQuat::FindBetweenNormals(-Z,(Foot-Knee).GetSafeNormal()),Knee);
        Rig[LBoot+J]=FTransform(FRotator(8.*In+7.*sin(PI*Step),-Side*58.*(1.-Move)+S*4.,0),Foot);

        V Shoulder=Rig[Chest].TransformPosition({0.,S*19.4,40.2});
        V Relax=Shoulder+Facing.RotateVector({7,S*7.,-51.});
        V Support=V(D.Seat+49.,Side*34.,D.Cushion+41.)-Origin;
        V Rest=V(D.Seat+39.,Side*39.+S*17.,D.Cushion+38.)-Origin;
        V Palm=FMath::Lerp(Relax,Support,Ease(.406,.56));
        Palm=FMath::Lerp(Palm,Rest,Ease(.61,.758));
        if(Outer)
        {
            // Pass the latch edge before switching to the inside bar.
            // Moving straight between grips would cut through the card.
            V Edge=M.DoorPoint({D.Rear-8.,Side*(D.Width-3.),D.Grip+6.});
            V Inner=M.DoorPoint({(D.Rear+D.Hinge)*.5+15.,Side*(D.Width-18.),D.PullHeight});
            V Contact=FMath::Lerp(M.GripPoint(),Edge,Ease(.385,.452));
            Contact=FMath::Lerp(Contact,Inner,Ease(.452,.577));
            Palm=FMath::Lerp(Palm,Contact-Origin,Ease(.0,.134)*(1.-Ease(.939,.99)));
        }
        V Wrist=Palm-(Palm-Shoulder).GetSafeNormal()*9.;
        V Elbow=SolveLimb(Shoulder,Wrist,Facing.RotateVector({-.56,S*.51,-.85}),28.9,25.3);
        FQuat Fore=FQuat::FindBetweenNormals(-Z,(Wrist-Elbow).GetSafeNormal());
        Rig[LArm+J]=FTransform(FQuat::FindBetweenNormals(-Z,(Elbow-Shoulder).GetSafeNormal()),Shoulder);
        Rig[LFore+J]=FTransform(Fore,Wrist);
        Rig[LHand+J]=FTransform(FQuat::FindBetweenNormals(-Z,(Palm-Wrist).GetSafeNormal()),Wrist);
    }
    if(H.Player)
    {
        H.Player->Wet(Host->Surface.Fabric);
        H.Player->Pose(Rig,0);
    }
    else
    {
        const Skin* Next=Patterns->Get(1,0,false,true);
        Next->Apply(H.Mesh,Rig,Next!=H.Shape,Patterns->Pos,Patterns->Out);
        H.Shape=Next;
    }
    H.Contact(Rig);
    if(H.Mesh->GetMaterial(1)) H.Mesh->SetMeshSectionVisible(1,SitWeight<.45);
    H.Mesh->SetVisibility(true,true);
}
