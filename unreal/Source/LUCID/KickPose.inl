// The ball starts 34 cm ahead and 10 cm right of the root. Lock the
// support boot beside it, then move the instep through the contact frame.
void FPedestrians::Kick()
{
    auto& H=*Hero;
    const auto& Match=Host->WillowGame.Game;
    double T=Match.Ready()?-Willow::Windup:Match.Elapsed;
    auto Ease=[&](double A,double B){return FMath::SmoothStep(A,B,T);};
    const double Lean=Match.Power*(1.-Ease(-.46,-.27));
    const double Start=Ease(-.46,-.053),Plant=Ease(-.45,-.202);
    const double Follow=Ease(-.014,.219);
    const double Reset=Ease(.58,1.36);
    const double Wind=Ease(-.46,-.177)*(1.-Ease(-.177,.013));
    const double Strike=Ease(-.145,.145);
    const double Body=Start*(1.-Reset),Arm=Plant*(1.-Reset);
    const double Breath=sin(H.Time*2.);
    V Hip(-35.-4.*Lean+Body*45.+Follow*(1.-Reset)*12.,-7.*Body,
          94.+.38*Breath-5.*Lean-9.*Wind-5.*Body);
    FTransform Rig[Bones];
    Rig[Chest]=FTransform(FRotator(-5.-Lean*9.-Body*12.,5.+20.*Wind-27.*Strike*(1.-Reset),
        -3.-9.*Body+11.*Follow*(1.-Reset)),Hip);
    Rig[Head]=FTransform(FRotator(-17.-7.*Lean+21.*Ease(-.09,.34)*(1.-Reset),0.,-2.*Body),
        Rig[Chest].TransformPosition({2.,0.,56.}));
    for(int J=0;J<2;++J)
    {
        const double S=J?1.:-1.;
        V Foot;
        double Pitch=0.,Yaw=S*6.;
        if(J==0)
        {
            const double Lift=sin(PI*Plant);
            Foot=V(-21.+47.*Plant*(1.-Reset),-12.,9.+14.*Lift+8.*sin(PI*Reset));
            Yaw-=10.*Arm;
        }
        else
        {
            const double Pull=Ease(-.29,-.145);
            const double Recover=Ease(.153,.566);
            const double Arc=sin(PI*Ease(.153,.566));
            double A=FMath::Lerp(-53.,-63.,Pull);
            A=FMath::Lerp(A,77.,Strike);
            A=FMath::Lerp(A,39.,Recover);
            // At t=0 the ankle is at X=7. The toe adds 16 cm and the
            // ball's near surface is at X=23.
            A=FMath::Lerp(A,-53.,Reset);
            Foot=V(A,10.+7.*Wind-6.*Follow*(1.-Reset),
                9.+36.*Pull*(1.-Ease(-.145,0.))+49.*Follow*(1.-Recover)+5.*Arc+14.*sin(PI*Reset));
            Pitch=-24.*Wind+17.*Follow*(1.-Recover);
            Yaw+=18.*Wind-12.*Strike*(1.-Reset);
        }
        const V Root=Hip+Y*(S*9.);
        V Knee=SolveLimb(Root,Foot,X+Y*(S*.13),44.,44.);
        Rig[LThigh+J]=FTransform(FQuat::FindBetweenNormals(-Z,(Knee-Root).GetSafeNormal()),Root);
        Rig[LShin+J]=FTransform(FQuat::FindBetweenNormals(-Z,(Foot-Knee).GetSafeNormal()),Knee);
        Rig[LBoot+J]=FTransform(FRotator(Pitch,Yaw,0.),Foot);
        H.Support[J].Held=false;
        H.FloorDelta[J]=0.;
        const V Shoulder=Rig[Chest].TransformPosition({0.,S*19.4,40.2});
        V Wrist=Shoulder+V(8.+S*(18.*Wind-18.*Strike*(1.-Reset)),
            S*(7.+(J?32.:44.)*Arm+7.*Lean),-51.+(J?19.:31.)*Arm+9.*Lean);
        V Elbow=SolveLimb(Shoulder,Wrist,{-1.,S*.57,-.83},28.9,25.3);
        FQuat Fore=FQuat::FindBetweenNormals(-Z,(Wrist-Elbow).GetSafeNormal());
        Rig[LArm+J]=FTransform(FQuat::FindBetweenNormals(-Z,(Elbow-Shoulder).GetSafeNormal()),Shoulder);
        Rig[LFore+J]=FTransform(Fore,Elbow);
        Rig[LHand+J]=FTransform(Fore,Wrist);
    }
    if(H.Player)
    {
        H.Player->Wet(Host->Surface.Fabric);
        H.Player->Pose(Rig,0);
    }
    else
    {
        auto* Next=Patterns->Get(1,0,false,true);
        Next->Apply(H.Mesh,Rig,Next!=H.Shape,Patterns->Pos,Patterns->Out);
        H.Shape=Next;
    }
    H.Contact(Rig);
    if(H.Mesh->GetMaterial(1)) H.Mesh->SetMeshSectionVisible(1,true);
    H.Mesh->SetVisibility(true,true);
}
