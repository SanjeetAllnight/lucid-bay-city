// A stitched ball. Truncating the edges of an icosahedron yields twelve
// pentagons and twenty hexagons. The leather panels bow out between seams.
void FWillowMatch::MakeBall()
{
    TArray<FVector> V,N,Poly;
    TArray<int32> I;
    TArray<FVector2D> UV;
    TArray<FColor> C;
    TArray<FVector> Corners;
    for(double A:{-1.,1.}) for(double B:{-1.,1.})
    {
        const double Phi=1.618033988749895*B;
        Corners.Add(FVector(0,A,Phi).GetSafeNormal());
        Corners.Add(FVector(A,Phi,0).GetSafeNormal());
        Corners.Add(FVector(Phi,0,A).GetSafeNormal());
    }
    auto Edge=[&](int A,int B){return A!=B && (Corners[A]|Corners[B])>.44;};
    auto Insert=[&](int A,int B){Poly.Add((Corners[A]*2.+Corners[B]).GetSafeNormal());};
    auto Patch=[&](FColor Face)
    {
        FVector Centre=FVector::ZeroVector;
        for(auto P:Poly) Centre+=P;
        Centre.Normalize();
        FVector Tangent,Side;
        Centre.FindBestAxisVectors(Tangent,Side);
        auto Angle=[&](FVector P){return atan2(P|Side,P|Tangent);};
        Poly.Sort([&](const FVector& A,const FVector& B){return Angle(A)<Angle(B);});
        auto Add=[&](FVector P,double Weight)
        {
            FVector Normal=(Centre*(1.-Weight)+P*Weight).GetSafeNormal();
            const bool Seam=Weight>.97;
            N.Add((Normal+Centre*(Seam?.02:.12)).GetSafeNormal());
            C.Add(Seam?FColor(8,10,11):Face);
            UV.Emplace(Seam?.72:.43,.01);
            return V.Add(Normal*(Willow::Radius-(Seam?.11:.03*Weight)));
        };
        auto Tri=[&](int A,int B,int D)
        {
            if((FVector::CrossProduct(V[B]-V[A],V[D]-V[A])|Centre)>0.) Swap(B,D);
            I.Append({A,B,D});
        };
        int Hub=Add(Centre,0.);
        const int Size=Poly.Num()*4;
        for(int K=0;K<Size;K++)
        {
            FVector A=Poly[K/4],B=Poly[(K/4+1)%Poly.Num()];
            FVector P=FMath::Lerp(A,B,(K%4)*.25).GetSafeNormal();
            for(double W:{.54,.948,1.}) Add(P,W);
        }
        for(int K=0;K<Size;K++)
        {
            int A=Hub+1+K*3,B=Hub+1+((K+1)%Size)*3;
            Tri(Hub,A,B);
            for(int J=0;J<2;J++)
            {
                Tri(A+J,A+J+1,B+J);Tri(B+J,A+J+1,B+J+1);
            }
        }
        Poly.Reset();
    };
    for(int A=0;A<12;A++)
    {
        for(int B=0;B<12;B++) if(Edge(A,B)) Insert(A,B);
        Patch(A%4?FColor(4,16,22):FColor(228,42,9));
        for(int B=A+1;B<12;B++) if(Edge(A,B))
        for(int D=B+1;D<12;D++) if(Edge(B,D) && Edge(A,D))
        {
            Insert(A,B);Insert(B,A);Insert(A,D);Insert(D,A);Insert(B,D);Insert(D,B);
            Patch(FColor(216,216,185));
        }
    }
    Ball->CreateMeshSection(0,V,I,N,UV,C,{},false);
    Shadow->CreateMeshSection(0,{{-23,-23,0},{23,-23,0},{-23,23,0},{23,23,0}},
        {0,2,1,1,2,3},{},{{0,0},{1,0},{0,1},{1,1}},
        {FColor(202,0,0),FColor(202,0,0),FColor(202,0,0),FColor(202,0,0)},{},false);
}

void FWillowMatch::MakeNet()
{
    TArray<int32> I;
    TArray<FVector> N;
    TArray<FVector2D> UV;
    TArray<FColor> Tint;
    auto Strand=[&](FVector Start,FVector End,FVector Across,int Segments)
    {
        int K=Rest.Num();
        FVector Face=FVector::CrossProduct(End-Start,Across).GetSafeNormal();
        if(Face.Y<0 || Face.Z>0) Face*=-1.;
        for(int S=0;S<=Segments;S++)
        {
            const auto P=FMath::Lerp(Start,End,double(S)/Segments);
            for(int Sign:{-1,1})
            {
                Rest.Add(P+Across*Sign);
                N.Add(Face); Tint.Emplace(157,171,146); UV.Emplace(.78,.01);
            }
            if(S<Segments) I.Append({K,K+2,K+1,K+1,K+2,K+3,K,K+1,K+2,K+1,K+3,K+2});
            K+=2;
        }
    };
    using namespace Willow;
    for(int X=-9;X<=9;X++)
    {
        double U=X*Post/10.;
        Strand({U,-NetDepth,0},{U,-NetDepth,Bar},{.61,0,0},12);
        Strand({U,0,Bar},{U,-NetDepth,Bar},{.61,0,0},2);
    }
    for(int Z=0;Z<=12;Z++)
    {
        double H=Bar*Z/12.;
        Strand({-Post,-NetDepth,H},{Post,-NetDepth,H},{0,0,.61},20);
        for(int A:{-1,1}) Strand({A*Post,0,H},{A*Post,-NetDepth,H},{0,0,.61},2);
    }
    for(int Y=1;Y<=4;Y++)
    {
        double D=-NetDepth*Y/5.;
        for(int A:{-1,1}) Strand({A*Post,D,0},{A*Post,D,Bar},{0,.54,0},3);
        Strand({-Post,D,Bar},{Post,D,Bar},{0,.54,0},4);
    }
    Net->CreateMeshSection(0,Rest,I,N,UV,Tint,{},false);
    NetPoints=Rest;
}

void FWillowMatch::UpdateBall()
{
    if(!Ball) return;
    const auto& B=Game.Shot;
    auto P=Game.Active()?B.P:Willow::Spots[0];
    Ball->SetWorldLocationAndRotation(World(P),FQuat(FVector::ForwardVector,B.Spin));
    double Height=P.H-Willow::Radius;
    P.H=1.48;
    Shadow->SetWorldLocation(World(P));
    const int Weight=FMath::RoundToInt(202.*(1.-FMath::SmoothStep(0.,116.,Height)));
    if(Weight!=Contact)
    {
        Contact=Weight;
        Shadow->SetVisibility(Weight>0);
        const FColor C(Weight,0,0);
        if(Weight) Shadow->UpdateMeshSection(0,{{-23,-23,0},{23,-23,0},{-23,23,0},{23,23,0}},
            {},{},{C,C,C,C},{});
    }
    Shadow->SetWorldScale3D(FVector(1.+.006*Height,1.+.006*Height,1.));
    // A damped travelling wave along the elastic mesh. Its two uprights
    // and the bar hold the edges fixed. No uploads outside an impact.
    bool Live=Game.Active() && B.Ripple>=0. && B.Ripple<1.1;
    if(Live || Ripple)
    {
        for(int K=0;K<Rest.Num();K++)
        {
            auto V=Rest[K];
            if(Live && V.Y<=-Willow::NetDepth+.01)
            {
                double R=FMath::Sqrt(FMath::Square(V.X-B.NetU)+FMath::Square(V.Z-B.NetH));
                double T=FMath::Max(0.,B.Ripple-R/834.);
                double Edge=FMath::Min(Willow::Post-FMath::Abs(V.X),FMath::Min(Willow::Bar-V.Z,V.Z));
                V.Y-=36.*sin(26.*T)*exp(-T*5.3-R*.011)*FMath::SmoothStep(0.,35.,Edge);
            }
            NetPoints[K]=V;
        }
        Net->UpdateMeshSection(0,NetPoints,{},{},{},{});
    }
    Ripple=Live;
}
