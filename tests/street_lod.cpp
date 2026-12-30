#include "../unreal/Source/LUCID/StreetLOD.h"
#include <cassert>

int main()
{
    using namespace StreetLOD;
    const double F=Focal(1920,76);
    auto Size=[&](double cm){return Coverage(F,176,cm*cm);};
    assert(Person(Size(330),-1)==0);
    assert(Person(Size(750),-1)==1);
    assert(Person(Size(1900),-1)==2);
    assert(Person(Size(4700),-1)==3);
    assert(Player(Size(330),-1)==0 && Player(Size(750),-1)==0);
    assert(Player(Size(1100),-1)==1 && Player(Size(1620),-1)==2);
    assert(Player(247,0)==0 && Player(247,1)==1);
    assert(Player(150,1)==1 && Player(150,2)==2);
    assert(Player(500,2)==0 && Player(115,0)==2);
    assert(Player(Coverage(Focal(1280,76),176,340.*340.),2)==0);
    assert(Person(800,3)==0 && Person(12,0)==3);
    assert(Person(160,1)==1 && Person(160,2)==2);
    assert(Person(60,3)==3 && Person(60,2)==2);
    assert(Person(Coverage(Focal(1920,32),176,4700.*4700.),3)<3);
    assert(Person(Coverage(Focal(1280,76),176,335.*335.),-1)==0);
    assert(CarClose(55,true) && !CarClose(55,false));
    assert(!CarClose(48,true) && CarClose(68,false));
    assert(WheelPeriod(130)==0 && WheelPeriod(80)<WheelPeriod(40));
}
