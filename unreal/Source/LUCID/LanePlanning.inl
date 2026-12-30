// Part of Street::Flow. Directed queues are rebuilt before these queries.
// Keep a merge in longitudinal order until both bodies are on separate,
// parallel paths through the stop line. The signal still has one owner.
static bool Parallel(const Car& A,const Car& B)
{
    return A.Lanes.EndsOutside()!=B.Lanes.EndsOutside() &&
        A.Lanes.Settled(A.Along) && B.Lanes.Settled(B.Along) &&
        A.Dir==A.Out && B.Dir==B.Out && !A.Bay() && !B.Bay();
}
static Pose Axis(const Car& C)
{
    Node B=C.From.Next(C.Dir);
    return {double(C.From.X()),double(C.From.Y()),double(B.I-C.From.I),double(B.J-C.From.J)};
}
static bool CanContinue(const Car& C)
{
    return C.Out==C.Dir && Roads::TwoThroughLanes(C.From.Next(C.Dir),C.Dir);
}
bool SideClear(const Car& C) const
{
    for(int I=Head[C.LinkId()];I>=0;I=Next[I])
    {
        const auto& Other=Cars[I];
        if(&Other==&C) continue;
        const double Gap=Other.Along-C.Along;
        if(Gap<0. && Other.Speed<5. && Other.Lanes.Settled(Other.Along) &&
           Other.Lanes.EndsOutside()==C.Lanes.Outer) continue;
        const double Margin=C.Half()+Other.Half()+140.;
        if(Gap>=0. ? Gap<Margin+C.Speed*.85 : -Gap<Margin+Other.Speed*1.4) return false;
    }
    return true;
}
void PickLane(Car& C)
{
    auto& Path=C.Lanes;
    Path.Planned=true;
    if(!Roads::TwoThroughLanes(C.From,C.Dir) || C.Pocket() || C.Bay()) return;
    if(Path.Outer)
    {
        if(!CanContinue(C))
        {
            // The car ahead keeps priority. Longitudinal following is
            // mandatory throughout this return, even in parallel traffic.
            Path.Start=2420.;
            Path.Finish=4540.;
        }
        return;
    }
    // Keep slower traffic to the right on uninterrupted multi-block runs.
    // Short links and the fixed service circuits stay in the inner lane.
    if(C.Service>=0 || C.Along>2230. || !CanContinue(C) ||
       (C.Cruise>1160. && C.Model!=Fleet::Van) || !SideClear(C)) return;
    Path.Start=std::max(2170.,C.Along+645.);
    Path.Finish=Path.Start+2130.;
}

// Work out a complete outward and return sweep before leaving the lane.
// Never reinterpret a red queue, a person or a moving vehicle as a stall.
double PlanBypass(Car& C,const VehicleFootprint* Blocks,int Number,const Person* People,int Total)
{
    auto& Path=C.Lanes;
    if(Path.Bypass || C.Committed || C.Along>4040. || C.Bay() || C.Pocket() ||
       (Path.Changing() && C.Along>=Path.Start)) return 1e6;
    const Pose Road=Axis(C);
    const double Lane=Path.Outer?Roads::OuterOffset:Roads::LaneOffset(C.From,C.Dir);
    const double Other=Path.Outer?Roads::LaneOffset(C.From,C.Dir):Roads::OuterOffset;
    for(int I=0;I<Number;I++)
    {
        const auto& O=Blocks[I];
        const double At=Road.Ahead(O.Body.X,O.Body.Y);
        const double Side=Road.Side(O.Body.X,O.Body.Y);
        if(At<C.Along || At>Entry+370. || std::abs(Side)>1030.) continue;
        const double Buffer=O.WidthOn(Road)+C.Width()+48.;
        const bool DelayMerge=Path.Outer && Path.Changing() &&
            std::abs(Side-Lane)>=Buffer && std::abs(Side-Other)<Buffer;
        if(std::abs(Side-Lane)>=Buffer && !DelayMerge)
        {
            // Cancel a discretionary move into a newly occupied lane.
            if(!Path.Outer && Path.Changing() && std::abs(Side-Other)<Buffer)
                Path=LanePath{false,true};
            continue;
        }
        if(O.Stopped<=0. || (!DelayMerge && std::abs(Side-Other)<Buffer) ||
           !Roads::TwoThroughLanes(C.From,C.Dir)) continue;
        const double Clearance=O.LengthOn(Road)+C.Half()+108.;
        const double Back=At+Clearance;
        const double End=std::min(Entry-C.Half()-90.,Back+1870.);
        const double Finish=DelayMerge?End:At-Clearance;
        const double Span=C.Model>=Fleet::Bus?1770.:C.Model==Fleet::Truck?1510.:1280.;
        const double Start=DelayMerge?Back:std::max({Exit+162.,C.Along+120.,Finish-1870.});
        const bool Return=!Path.Outer && !CanContinue(C);
        if(Start<C.Along || Finish-Start<Span || (Return && End-Back<Span)) continue;
        // Keep steering room while the driver proves they are stationary.
        // Do not creep closer with each re-evaluation.
        const double Wait=std::max(0.,(DelayMerge?Path.Start:Finish-Span-250.)-C.Along);
        if(O.Stopped<1.35 || !SideClear(C)) return Wait;
        Car Trial=C;
        Trial.Lanes={Path.Outer,true,true,Start,Finish,Return?Back:0.,Return?End:0.};
        // Sample the whole manoeuvre with padded bumpers and mirrors. The
        // offset of a rotated rear corner matters most on long vehicles.
        for(double S=Start;S<Entry;S+=49.)
        {
            Pose Q;
            Trial.Locate(S,Q);
            const double Lateral=Road.Side(Q.X,Q.Y);
            const double Extent=std::abs(Road.FX*Q.FY-Road.FY*Q.FX)*C.Half()+
                std::abs(Road.FX*Q.FX+Road.FY*Q.FY)*C.Width();
            if(Lateral-Extent<9. || Lateral+Extent>683.) return Wait;
            for(int J=0;J<Number;J++)
                if(Blocks[J].Touches(Q,C.Half()+110.,C.Width()+50.)) return Wait;
            for(int J=0;J<Total;J++)
                if(std::abs(Q.Ahead(People[J].X,People[J].Y))<C.Half()+115. &&
                   std::abs(Q.Side(People[J].X,People[J].Y))<C.Width()+85.) return Wait;
        }
        Path=Trial.Lanes;
        break;
    }
    return 1e6;
}

// Recheck the actual path while passing. A player might pull away or
// turn across the lane after the initial clearance check.
static double VehicleGap(const Car& C,const VehicleFootprint& O,bool& Crossing)
{
    Node B=C.From.Next(C.Dir);
    const double Dx=std::abs(O.Body.X-B.X()),Dy=std::abs(O.Body.Y-B.Y());
    if(std::max(Dx,Dy)<1270.+O.Half) Crossing=true;
    if(Dx>10400. || Dy>10400.) return 1e6;
    Pose Road=Axis(C);
    const double Ahead=Road.Ahead(O.Body.X,O.Body.Y);
    const double Side=std::abs(Road.Side(O.Body.X,O.Body.Y));
    if(Ahead<C.Along-82. && C.Along<Entry) return 1e6;
    if(Side>1130. && std::max(Dx,Dy)>2530.) return 1e6;
    if(C.Body.Ahead(O.Body.X,O.Body.Y)<0. && std::max(Dx,Dy)>2530.) return 1e6;
    const double Begin=std::max(C.Along,std::min(Entry,Ahead-O.Half-C.Half()-290.));
    const double Stop=std::min(8000.+Exit,Ahead<Entry-480.?Ahead+O.Half+C.Half()+190.:8000.+Exit);
    double Along=Begin-C.Along;
    for(double S=Begin;S<=Stop;S+=52.)
    {
        Pose Q;
        double Rate=C.Locate(S,Q);
        if(O.Touches(Q,C.Half()+90.,C.Width()+38.)) return std::max(0.,Along-55.);
        Along+=52.*Rate;
    }
    return 1e6;
}
