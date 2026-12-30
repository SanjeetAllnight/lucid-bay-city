#include "../unreal/Source/LUCID/Traffic.h"
#include <cassert>
#include <cstdio>
using namespace Street;

bool overlap(const Car& a,const Car& b)
{
    const auto& p=a.Body; const auto& q=b.Body;
    if(std::abs(p.X-q.X)>1100 || std::abs(p.Y-q.Y)>1100) return false;
    auto separates=[](const Car& A,const Car& B){
        auto u=A.Body,v=B.Body;
        double dot=std::abs(u.FX*v.FX+u.FY*v.FY),cross=std::abs(u.FX*v.FY-u.FY*v.FX);
        return std::abs(u.Ahead(v.X,v.Y))>A.Half()+dot*B.Half()+cross*B.Width() ||
               std::abs(u.Side(v.X,v.Y))>A.Width()+dot*B.Width()+cross*B.Half();
    };
    return !separates(a,b) && !separates(b,a);
}
int main()
{
    Flow f;
    int turns=0,trips=0,signals=0,park=0;
    for(int k=0;k<30*360;k++)
    {
        if(k==30*90) f.Rain=.85;
        if(k==30*200) f.Rain=0;
        f.StepPeople(1./30,nullptr,0,[](double x,double y){return x>0 && y>2400?39.:0.;});
        // Occupancy checks use local cells, not all vehicle pairs.
        if(k%3) continue;
        int head[51*51],next[Count];
        std::fill_n(head,51*51,-1);
        for(int i=0;i<Count;i++)
        {
            auto& c=f.Cars[i];
            assert(Roads::Allowed(c.From.Next(c.Dir),c.Dir,c.Out));
            assert(!Southbank::OpenWater(c.X(),c.Y()));
            assert(std::max(std::abs(c.X()),std::abs(c.Y()))<=CityPlan::Limit);
            if(c.Indicator) signals++;
            int cell=int(c.X()/4000+25)*51+int(c.Y()/4000+25);
            for(int dx=-1;dx<=1;dx++) for(int dy=-1;dy<=1;dy++)
            {
                int id=cell+dx*51+dy;
                if(id<0 || id>=51*51) continue;
                for(int j=head[id];j>=0;j=next[j]) if(overlap(c,f.Cars[j]))
                {
                    for(int n:{i,j})
                    {
                        auto& a=f.Cars[n];
                        printf("tick %d car %d model %d (%d,%d) %d->%d s %.0f %.0f %.0f speed %.0f\n",
                            k,n,a.Model,a.From.I,a.From.J,a.Dir,a.Out,a.Along,a.X(),a.Y(),a.Speed);
                    }
                    return 1;
                }
            }
            next[i]=head[cell];head[cell]=i;
        }
    }
    for(auto& c:f.Cars)
    {
        turns+=c.Turns;trips+=c.Trips;
        if(c.Service>=0) {park+=c.Trips;printf("service %d trips %d distance %.0f m\n",c.Service,c.Trips,c.Travel*.01);}
        assert(c.Travel>15000);
    }
    assert(turns>1000 && trips>0 && signals && park);
    printf("%d turns, %d arrivals, %d service visits\n",turns,trips,park);
    // Hold a loaded approach across several cycles. The second pedestrian
    // remains on the far side after the first has crossed.
    Flow crossing;
    auto& car=crossing.Cars[0];
    for(int i=0;i<4;i++)
    {
        auto& tail=crossing.Cars[Count-1-i];
        tail.From=car.From;
        tail.Dir=tail.Out=0;
        tail.Along=5400.-i*950.;
        tail.Speed=0;
        tail.Locate(tail.Along,tail.Body);
    }
    Person group[]={{car.From.Next(0).X()-1070.,car.From.Y()+192.},{car.From.Next(0).X()-1070.,car.From.Y()+555.}};
    for(int k=0;k<3900;k++)
    {
        crossing.StepPeople(1./30,group+(k>=660),k>=660?1:2,[](double,double){return 0.;});
        assert(!car.Committed && car.Leg==0);
        assert(!car.Contains(group[1].X,group[1].Y));
    }
    assert(car.Speed<1 && car.Brake);
    double before[4];
    for(int i=0;i<4;i++)
    {
        const auto& q=crossing.Cars[Count-1-i];
        assert(q.Brake && q.Speed<1 && !q.Committed);
        before[i]=q.Travel;
    }
    for(int k=0;k<30*150;k++)
        crossing.StepPeople(1./30,nullptr,0,[](double,double){return 0.;});
    for(int i=0;i<4;i++) assert(crossing.Cars[Count-1-i].Travel>before[i]+4000.);
    std::puts("Crossing protected until both walkers leave. Queue cleared.");
    // Slow walkers may outlast the all-red period. A person near the far
    // pavement still owns the crossing after the green phase begins.
    Flow slow;
    Node junction=Roads::Hubs[0];
    int box=junction.Index();
    assert(!slow.CanEnter(box));
    slow.Time=33;
    slow.Owners[box]=0;
    assert(!slow.CanEnter(box));
    slow.Owners[box]=-1;
    assert(slow.CanEnter(box));
    Person walkers[]={{junction.X()+1120.,junction.Y()-1010.,box},
                      {junction.X()+1120.,junction.Y()-1010.,box}};
    for(int i=0;i<30*32;++i)
    {
        walkers[0].Y=junction.Y()+std::min(1010.,-1010.+i*4.);
        walkers[1].Y=junction.Y()+std::min(1010.,-1010.+i*2.11);
        slow.StepPeople(1./30,walkers+(i>=505),i>=505?1:2,[](double,double){return 0.;});
        assert(slow.Owners[box]<0);
        assert(!slow.Blocked(walkers[1].X,walkers[1].Y));
    }
    std::puts("Late pedestrian retains exclusive clearance across green.");
}
