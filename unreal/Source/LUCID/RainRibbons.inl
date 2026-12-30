// The same footprint index protects pedestrians, the lens, the falling
// segment and its landing. Only a 64 KiB neighbourhood needs a GPU copy.
void ASurveyWalker::RefreshCover(FVector Eye)
{
    constexpr int Size=256, Step=25, Half=Step*Size/2;
    if(FVector::DistSquared2D(Eye,ShelterOrigin)<400.*400.) return;
    ShelterOrigin=FVector(FMath::GridSnap(Eye.X,400.),FMath::GridSnap(Eye.Y,400.),0.);
    const FVector Low=ShelterOrigin-FVector(Half,Half,0);
    const FIntPoint Min=Bay::Cell(Low), Max=Bay::Cell(ShelterOrigin+FVector(Half,Half,0));
    TArray64<uint8> Pixels;
    Pixels.SetNumZeroed(Size*Size);
    NearbyShelters.Reset();
    TSet<int> Seen;
    for(int X=Min.X;X<=Max.X;++X) for(int Y=Min.Y;Y<=Max.Y;++Y)
    {
        auto* Ids=ShelterCells.Find({X,Y});
        if(!Ids) continue;
        for(int Id:*Ids)
        {
            if(Seen.Contains(Id)) continue;
            Seen.Add(Id);
            const auto& B=Shelters[Id];
            auto Texel=[](double D){return FMath::Clamp(FMath::RoundToInt(D/Step),0,int(Size));};
            const int X0=Texel(B.Min.X-Low.X),X1=Texel(B.Max.X-Low.X);
            const int Y0=Texel(B.Min.Y-Low.Y),Y1=Texel(B.Max.Y-Low.Y);
            if(X0>=X1 || Y0>=Y1) continue;
            NearbyShelters.Add(B);
            for(int Row=Y0;Row<Y1;Row++)
                FMemory::Memset(Pixels.GetData()+Row*Size+X0,255,X1-X0);
        }
    }
    if(!CoverTex)
    {
        CoverTex=UTexture2D::CreateTransient(Size,Size,PF_G8,NAME_None,Pixels);
        if(!CoverTex) return;
        CoverTex->SRGB=false;
        CoverTex->NeverStream=true;
        CoverTex->Filter=TF_Bilinear;
        CoverTex->AddressX=CoverTex->AddressY=TA_Clamp;
        CoverTex->UpdateResource();
    }
    else
    {
        static const FUpdateTextureRegion2D Region(0,0,0,0,Size,Size);
        auto* Upload=new TArray64<uint8>(MoveTemp(Pixels));
        CoverTex->UpdateTextureRegions(0,1,&Region,Size,1,Upload->GetData(),
            [Upload](uint8*,const FUpdateTextureRegion2D*){delete Upload;});
    }
    const FLinearColor At(ShelterOrigin.X*.01,ShelterOrigin.Y*.01,100./(Size*Step));
    UMaterialInstanceDynamic* Mats[]={WetRoad.Get(),Life?Life->StreetFinish():nullptr,Life?Life->TrimFinish():nullptr};
    for(auto* M:Mats) if(M)
    {
        M->SetTextureParameterValue(TEXT("CoverTex"),CoverTex);
        M->SetVectorParameterValue(TEXT("CoverOrigin"),At);
    }
}

struct FRainBatch
{
    // Fixed seeds keep each flight in world space on camera turns. The
    // velocity is evaluated at landing time, constant for one trajectory.
    struct FSeed { double X,Y,Speed,Offset,Span,Strength; };
    TArray<FSeed> Seeds;
    TArray<FVector> Points;
    TArray<FColor> Tint;
    static constexpr int Flights=1950;
    static constexpr double Radius=1580.;
    FRainBatch()
    {
        FRandomStream R(98513);
        Seeds.Reserve(Flights);
        for(int I=0;I<Flights;++I)
            Seeds.Add({Radius*2*R.FRand(),Radius*2*R.FRand(),715.+270.*R.FRand(),
                       R.FRand(),.009+.011*R.FRand(),.52+.48*R.FRand()});
        Points.Reserve(4096);
        Tint.Reserve(4096);
    }
    void Begin()
    {
        Points.Reset();
        Tint.Reset();
    }
    void Add(FVector Head,FVector Tail,FVector Eye,double Width,double Opacity,FColor Sky)
    {
        if(Opacity<.012 || Points.Num()>=4096) return;
        FVector Right=FVector::CrossProduct(Head-Eye,Tail-Head).GetSafeNormal()*Width;
        Sky.A=uint8(255.*FMath::Clamp(Opacity,0.,1.));
        Points.Add(Head-Right);
        Points.Add(Head+Right);
        Points.Add(Tail-Right*.31);
        Points.Add(Tail+Right*.31);
        for(int I=0;I<4;++I) Tint.Add(Sky);
    }
    void Submit(UProceduralMeshComponent* Mesh)
    {
        if(Points.IsEmpty())
        {
            if(Mesh->IsVisible()) Mesh->SetVisibility(false);
            return;
        }
        if(!Mesh->IsVisible()) Mesh->SetVisibility(true);
        // Grow in pages. Empty slots collapse to a point, so changing rain
        // intensity needs neither a new draw nor a topology rebuild.
        auto* Current=Mesh->GetProcMeshSection(0);
        int Capacity=Current?Current->ProcVertexBuffer.Num():0;
        bool Grow=Points.Num()>Capacity;
        if(Grow) Capacity=FMath::DivideAndRoundUp(Points.Num(),512)*512;
        const FVector Pad=Points.Last();
        while(Points.Num()<Capacity) {Points.Add(Pad);Tint.Add(FColor(0,0,0,0));}
        if(!Grow)
        {
            Mesh->UpdateMeshSection(0,Points,{},{},Tint,{});
            return;
        }
        TArray<FVector2D> UV;
        TArray<int32> Indices;
        UV.Reserve(Capacity);
        Indices.Reserve(Capacity*3/2);
        for(int I=0;I<Capacity;I+=4)
        {
            UV.Append({{0,0},{1,0},{0,1},{1,1}});
            Indices.Append({I,I+2,I+1,I+1,I+2,I+3});
        }
        Mesh->CreateMeshSection(0,Points,Indices,{},UV,Tint,{},false);
    }
};

// Run after chase collision, zoom, seat animation and photo-mode offsets.
void ASurveyWalker::DrawWeather(const FMinimalViewInfo& View)
{
    const FVector Eye=View.Location;
    RefreshCover(Eye);
    if(Rain<.022 && (!Motion || Motion->Splashes.IsEmpty()))
    {
        if(Drops->IsVisible()) Drops->SetVisibility(false);
        return;
    }
    if(!Ribbons) Ribbons=MakeShared<FRainBatch>();
    auto& Batch=*Ribbons;
    Batch.Begin();
    const double Day=Life?Life->Clock.Day():.6;
    const FColor Sky(132+71*Day,163+63*Day,205+48*Day);
    const FVector Forward=View.Rotation.Vector();
    const double Focal=FMath::Max(180.,ViewPixels);
    constexpr double Radius=FRainBatch::Radius;
    const bool Under=Sheltered(Eye);
    const double Near=Under?165.:95.;
    auto Wrap=[](double U){return U-2.*Radius*FMath::RoundToDouble(U/(2.*Radius));};
    // Tyre mist shares the same thin, soft-edged ribbons as the rain.
    if(Motion) for(const FTransform& S:Motion->Splashes)
    {
        const FVector Head=S.GetLocation();
        const double Axial=(Head-Eye)|Forward;
        if(Axial<Near) continue;
        const FVector Scale=S.GetScale3D();
        Batch.Add(Head,Head-S.GetRotation().GetAxisZ()*Scale.Z*100.,Eye,
                  .48+Scale.X*39.,FMath::Min(.31,Scale.X*28.),Sky);
    }
    const double Seconds=StormTime;
    const int Active=FMath::Clamp(FMath::RoundToInt(Rain*FRainBatch::Flights),0,FRainBatch::Flights);
    constexpr double After=.083;
    for(int I=0;I<Active;++I)
    {
        const auto& Seed=Batch.Seeds[I];
        const double Period=780./Seed.Speed+After;
        const double Remain=Period*(1.-FMath::Frac(Seconds/Period+Seed.Offset))-After;
        const double At=Seconds+Remain;
        const double Gust=FMath::Sin(At*.69);
        const FVector Wind(94.+72.*Gust,-52.+27.*FMath::Cos(At*.39),-Seed.Speed);
        FVector Hit(Eye.X+Wrap(Seed.X+At*94.-105.*FMath::Cos(At*.69)-Eye.X),
                    Eye.Y+Wrap(Seed.Y-At*52.+69.*FMath::Sin(At*.39)-Eye.Y),0);
        const double Dist2=FVector::DistSquared2D(Hit,Eye);
        if(Dist2>Radius*Radius) continue;
        // The floor at the impact is independent of the camera. Flood
        // displacement follows the surveyed surface, never the wetness mask.
        const double Base=ActiveGround(Hit);
        const double Rise=FMath::Max(0.,Depth(Hit)*.1-1.2);
        Hit.Z=FMath::Max(Base+Rise,Eye.Z-455.);
        if(Remain<=0 && Hit.Z>Base+Rise+1.) continue;
        FVector Head=Hit-Wind*FMath::Max(0.,Remain);
        const FVector Ray=Head-Eye;
        const double Axial=Ray|Forward;
        if(Axial<Near || Axial*Axial<.18*Ray.SizeSquared()) continue;
        double Fade=FMath::SmoothStep(Near,Near+135.,Axial)*(1.-FMath::SmoothStep(1180.*1180.,Radius*Radius,Dist2));
        if(Fade<.04) continue;
        // Test both the vertical shadow and the windward roof crossing.
        // This prevents rain appearing below the leeward edge when a gust
        // changes direction. Roof height also works underneath the railway.
        bool Block=false;
        for(const auto& B:NearbyShelters)
        {
            if(Head.Z>B.Max.Z) continue;
            const FVector Roof=Head+Wind*((B.Max.Z-Head.Z)/Wind.Z);
            if(B.IsInsideOrOnXY(Head) || B.IsInsideOrOnXY(Roof) ||
               (Remain<.035 && B.IsInsideOrOnXY(Hit)))
            { Block=true;break; }
        }
        if(Block) continue;
        if(Remain<=0)
        {
            // Brief opposing crown jets on exposed surfaces. One landing
            // point stays fixed while the droplets expand and fall.
            if(Axial>820. || (I&1) || Sheltered(Hit+FVector(0,0,3))) continue;
            double Age=-Remain/After;
            double RiseCm=(2.+3.6*Seed.Strength)*4.*Age*(1.-Age);
            const FVector Side=FVector(-Ray.Y,Ray.X,0).GetSafeNormal();
            for(double S:{-1.,1.})
            {
                FVector A=Hit+Side*S*(.6+Age*5.)+FVector(0,0,.9+RiseCm);
                Batch.Add(A,A-Side*S*1.5-FVector(0,0,1.6),Eye,.67,Fade*(1.-Age)*.48,Sky);
            }
            continue;
        }
        // Limit projected length and width even at long photo focal lengths.
        const double Pixel=Axial/Focal;
        const double Exposure=FMath::Min(Seed.Span,23.*Pixel/Seed.Speed);
        const double Width=FMath::Clamp(.54+.79*Pixel,.76*Pixel,1.32*Pixel);
        Fade*=FMath::SmoothStep(0.,.065,Period-After-Remain);
        double Alpha=(.26+.29*Rain)*Seed.Strength*Fade;
        Batch.Add(Head,Head-Wind*Exposure,Eye,Width,Alpha,Sky);
    }
    Batch.Submit(Drops);
}
