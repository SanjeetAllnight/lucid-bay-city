// From the project root. stdout is also the machine-readable input for the map.
#include "../unreal/Source/LUCID/CityPlan.h"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>
#include <algorithm>
using namespace CityPlan;

int main()
{
    static_assert(Pitch==8000 && NorthOffset==-3250, "Check road shader and Traffic.h before changing grid");
    static_assert(Front<Tower+200 && Front<Sidewalk && Sidewalk<Pitch);
    static_assert(2*Span*Pitch>2*Limit);
    static_assert(District(Core,0)==1 && District(0,Core)==2 && District(-Core,0)==3 && District(0,-Core)==4);
    static_assert(District(Core,Core)==2 && District(-Core,-Core)==4);
    // Check the full channel section independently of the render meshes.
    for(int y=-32000;y<=32000;y+=10)
    {
        int d=AbsCoord(y);
        bool channel=d<30300 && AbsCoord(d-16000)>1100;
        bool jetty=d<=440 || AbsCoord(d-8000)<=440 || AbsCoord(d-24000)<=440;
        assert(Southbank::OpenWater(-87250,y)==channel);
        assert(Southbank::OpenWater(-86350,y)==(channel && !jetty));
        assert(!Southbank::OpenWater(-84250,y) && !Southbank::OpenWater(-90250,y));
    }
    for(int y=-24000;y<=24000;y+=8000)
    {
        assert(Southbank::Rise(-91250,y,0)==0);
        assert(Southbank::Rise(-82350,y,0)==15);
        assert(Southbank::Rise(-81950,y,0)==0);
        for(int x=-91250;x<-81950;x+=20)
            assert(Southbank::Abs(Southbank::Rise(x+20,y,0)-Southbank::Rise(x,y,0))<=.751);
    }
    // The two market halls occupy imported towers without imported sidewalks.
    // Their trim variants open the street level while retaining the roofs.
    static_assert(Stops[0].X==North(0)-3050 && Stops[0].Y==East(4));
    for(int i:{-1,0})
    {
        assert(ImportedBuilding(i,4) && !ImportedWalk(i,4));
        int tag=(4+8)*32+7-i;
        assert(std::filesystem::file_size("unreal/Content/EastMarket/SM_trim_Market_"+std::to_string(tag)+".uasset")>0);
    }
    int lots=0, roads=0, walks=0, buildings=0, reserved=0;
    const char* useNames[]={"standard","tower","plaza","freight","depot","park","school","quay","inlet"};
    for(int i=-Span;i<Span;i++) for(int j=-Span;j<Span;j++)
    {
        ++lots;
        roads+=ImportedRoad(i,j);
        walks+=ImportedWalk(i,j);
        buildings+=ImportedBuilding(i,j);
        int zone=District(North(i),East(j));
        assert(Kit[zone].MinFloors>0 && Kit[zone].MinFloors<=Kit[zone].MaxFloors);
        // Imported meshes are named by floor(east/80), floor((south-32.5)/80).
        const int key=(j+8)*32+7-i;
        if(key>=0 && key<=999)
        {
            const auto id=std::to_string(1000+key).substr(1);
            auto exists=[&](std::string kind){
                return std::filesystem::exists("unreal/Content/BayCity_04/Meshes/SM_"+kind+"_"+id+".uasset");
            };
            assert(exists("facade")==ImportedBuilding(i,j));
            assert(exists("shop")==ImportedWalk(i,j));
        }
        auto use=Reserve(i,j);
        if(use==Use::Standard) continue;
        ++reserved;
        assert(!ImportedBuilding(i,j));
        assert(std::max(AbsCoord(North(i)),AbsCoord(East(j)))+Pitch/2<=Limit);
        const int zones[]={0,1,1,2,2,4,4,3,3};
        assert(zone==zones[int(use)]);
        std::cout<<"site,"<<useNames[int(use)]<<","<<North(i)<<","<<East(j)<<"\n";
    }
    assert(lots==784 && roads==64 && walks==72 && buildings==144 && reserved==23);
    for(int k=0;k<5;k++)
    {
        auto p=Stops[k];
        assert(District(p.X,p.Y)==k);
        std::cout<<"stop,"<<k<<","<<p.X<<","<<p.Y<<"\n";
    }
    for(int k=-12;k<=12;k++)
        std::cout<<"road,"<<int(Classify(k))<<","<<k*Pitch+NorthOffset<<","<<k*Pitch<<"\n";
    std::cerr<<lots<<" lots, "<<lots-roads<<" road tiles, "<<lots-walks<<" slabs, "
             <<lots-buildings<<" generated buildings, "<<reserved<<" planning reservations PASS\n";
}
