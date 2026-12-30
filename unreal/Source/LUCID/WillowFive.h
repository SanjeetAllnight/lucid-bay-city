#pragma once
#include <algorithm>
#include <cmath>

// The north pitch faces west. Local U runs right along the bar, D is
// distance in front of the goal and H is height above the turf, in cm.
namespace Willow
{
constexpr double Radius=11., Post=141., Bar=182., Tube=5., NetDepth=68.;
constexpr double PitchNorth=1520.,GoalEast=-2290.,Surface=17.6;
constexpr double Gravity=981., Windup=.46, Ring=31., CentrePower=.65;
constexpr int Count=5;
struct Point {double U=0,D=0,H=0;};
struct Mark {double U,H;};
constexpr Point Spots[]={{0,810,Radius},{-190,907,Radius},{194,1040,Radius},
                          {111,1190,Radius},{-138,1365,Radius}};
constexpr Mark Corners[]={{-75,67},{77,120},{-84,127},{83,46},{-60,119}};
constexpr bool UnderLights(double Hour) {return Hour>=17. && Hour<22.;}
enum class Stage { Off, Aim, Loading, Swing, Flight, End };
enum Sound { Boot=1, Woodwork=2, Ribbon=4, Bounce=8 };

struct Ball
{
    Point P,V;
    double Age=0.,Wet=0.,Spin=0.,Rate=0.,Ripple=-1.,NetU=0.,NetH=0.,ScoredAt=0.;
    bool Goal=false,Hit=false,Behind=false,PostHit=false,Over=false;
    int Points() const {return Hit?3:Goal?1:0;}
    void Launch(Point Origin,Mark Aim,double Power,double Rain)
    {
        *this=Ball{};
        Wet=std::clamp(Rain,0.,1.);
        P=Origin;
        // Aim is calibrated to the middle of the green band. A lighter
        // strike drops earlier. A hard one keeps rising past the same mark.
        const double Speed=std::clamp(Power,0.,1.)*1560.+810.;
        const double T=P.D/(810.+1560.*CentrePower);
        V.D=-Speed;
        V.U=(Aim.U-P.U)*Speed/P.D;
        V.H=(Aim.H-Radius+.5*Gravity*T*T*(1.+.000021*P.D))*Speed/P.D;
        Rate=-Speed/(Radius*4.);
    }
    // Resolve the round posts and bar as cylinders. A deflection that
    // still carries the entire ball over the line is a valid goal.
    bool Pipe(double& Axis,double& Velocity,double Centre)
    {
        double A=Axis-Centre,B=P.D;
        double L=std::sqrt(A*A+B*B);
        if(L>=Tube+Radius || L<1.e-7) return false;
        A/=L;B/=L;
        Axis=Centre+A*(Tube+Radius); P.D=B*(Tube+Radius);
        const double Dot=A*Velocity+B*V.D;
        if(Dot>=0.) return false;
        Velocity-=1.63*Dot*A;
        V.D-=1.63*Dot*B;
        return true;
    }
    int Step(double Dt,Mark Target)
    {
        int Sounds=0;
        Age+=Dt;
        if(Ripple>=0) Ripple+=Dt;
        const double Speed=std::sqrt(V.U*V.U+V.H*V.H+V.D*V.D);
        const double Drag=std::max(0.,1.-.000031*Speed*Dt);
        V.D*=Drag; V.U*=Drag; V.H=V.H*Drag-Gravity*Dt;
        P.U+=V.U*Dt;P.D+=V.D*Dt;P.H+=V.H*Dt;
        Spin+=Rate*Dt;
        if(P.H<Radius)
        {
            P.H=Radius;
            if(V.H<-130.) Sounds|=Bounce;
            V.H=V.H<-58.?-V.H*(.54-.17*Wet):0.;
            const double Grip=std::exp(-(1.47-.45*Wet)*Dt);
            V.U*=Grip;V.D*=Grip;
            Rate=-V.D/Radius;
        }
        if(std::abs(P.D)<Radius+Tube)
        {
            const bool Side=P.H<=Bar+Tube && Pipe(P.U,V.U,P.U<0.?-Post:Post);
            const bool Top=std::abs(P.U)<=Post+Tube && Pipe(P.H,V.H,Bar);
            if(Side || Top)
            {
                PostHit=true;
                Sounds|=Woodwork;
                Rate*=-.52;
            }
        }
        if(!Behind && P.D<=-Radius)
        {
            Behind=true;
            Over=P.H>=Bar-Tube;
            Goal=std::abs(P.U)<Post-Tube && P.H<Bar-Tube;
            if(Goal)
            {
                ScoredAt=Age;
                const double A=P.U-Target.U,B=P.H-Target.H;
                Hit=A*A+B*B<=Ring*Ring;
            }
        }
        if(Goal && P.D<0.)
        {
            if(P.D<Radius-NetDepth)
            {
                P.D=Radius-NetDepth;
                if(Ripple<0.)
                {
                    Ripple=0.;NetU=P.U;NetH=P.H;
                    Sounds|=Ribbon;
                }
                V.D=std::min(113.,-V.D*.12);
                V.H*=.31;V.U*=.27;Rate*=.36;
            }
            if(std::abs(P.U)>Post-Radius)
            {
                P.U=std::copysign(Post-Radius,P.U);
                V.U*=-.28;
            }
            if(P.H>Bar-Radius) {P.H=Bar-Radius;V.H*=-.32;}
        }
        // The rebound boards and backstop keep missed kicks on the pitch.
        if(P.D<-148.+Radius && P.H<481.)
        {
            P.D=-148.+Radius;V.D=std::abs(V.D)*.32;V.U*=.56;Rate*=-.3;
        }
        if(std::abs(P.U)>500.-Radius && P.H<110.)
        {
            P.U=std::copysign(500.-Radius,P.U);
            V.U*=-.46;
        }
        return Sounds;
    }
};

struct Round
{
    Stage Phase=Stage::Off;
    int Index=0,Score=0,Goals=0,Bullseyes=0;
    int Record[Count]{};
    bool Lights=false;
    double Time=0.,Power=0.,Elapsed=0.,Wet=0.,ReadyAt=0.;
    Ball Shot;
    Mark Aim;
    bool Active() const {return Phase!=Stage::Off;}
    bool Ready() const {return Phase==Stage::Aim || Phase==Stage::Loading;}
    int DisplayScore() const {return Score+(Phase==Stage::Flight?Shot.Points():0);}
    double FlightLength() const {return Shot.Behind?1.58:2.14;}
    Mark Target(double At) const
    {
        Mark P=Corners[Index];
        if(Lights)
        {
            P.U+=30.*std::sin(At*1.83+Index*2.1);
            P.H+=14.*std::cos(At*2.3+Index*1.4);
        }
        return P;
    }
    void Prepare()
    {
        Shot={};
        Shot.P=Spots[Index];
        Aim={0.,86.};
        Phase=Stage::Aim;
        ReadyAt=Time;
        Elapsed=Power=0.;
    }
    void Begin(bool Evening)
    {
        *this=Round{};
        Lights=Evening;
        Prepare();
    }
    void Adjust(double Side,double Height)
    {
        if(!Ready()) return;
        Aim.U=std::clamp(Aim.U+Side,-214.,214.);
        Aim.H=std::clamp(Aim.H+Height,Radius,237.);
    }
    void Charge() {if(Phase==Stage::Aim) {Power=0.;Phase=Stage::Loading;}}
    void Strike(double Rain)
    {
        if(Phase!=Stage::Loading) return;
        Elapsed=-Windup;
        Phase=Stage::Swing;
        Wet=Rain;
    }
    int Advance(double Seconds)
    {
        int Sounds=0;
        // Resolve a fast shot in steps shorter than a post diameter.
        while(Seconds>1.e-8 && Active() && Phase!=Stage::End)
        {
            const double Dt=std::min(Seconds,1./360.);
            Time+=Dt;Seconds-=Dt;
            if(Phase==Stage::Loading) Power=std::min(1.,Power+Dt/1.05);
            if(Phase==Stage::Swing || Phase==Stage::Flight) Elapsed+=Dt;
            if(Phase==Stage::Swing && Elapsed>=0)
            {
                Shot.Launch(Spots[Index],Aim,Power,Wet);
                Phase=Stage::Flight;
                Sounds|=Boot;
            }
            if(Phase!=Stage::Flight) continue;
            Sounds|=Shot.Step(Dt,Target(Time));
            if(Shot.Age<FlightLength()) continue;
            Record[Index]=Shot.Points();
            Score+=Shot.Points();
            Goals+=int(Shot.Goal);Bullseyes+=int(Shot.Hit);
            if(Index+1==Count) Phase=Stage::End;
            else { ++Index; Prepare(); }
        }
        return Sounds;
    }
};
}
