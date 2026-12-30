#include "../unreal/Source/LUCID/StreetPacking.h"
#include "../unreal/Source/LUCID/CityPlan.h"
#include <initializer_list>
#include <cassert>
#include <cmath>

int main()
{
    using namespace StreetPacking;
    static_assert(CityPlan::Span*CityPlan::Pitch+CityPlan::Pitch<Limit);
    constexpr double Half=Step*.5;
    auto check=[](double x,double y,double z)
    {
        uint32_t a=Grid(x),b=Grid(y),c=Grid(z);
        uint32_t key=Page(a,b,c);
        assert(std::abs(Decode(uint16_t(a),key,0)-x)<=Half);
        assert(std::abs(Decode(uint16_t(b),key,1)-y)<=Half);
        assert(std::abs(Decode(uint16_t(c),key,2)-z)<=Half);
    };
    check(-Limit,0.,Limit);
    for(int i=-32;i<=32;++i) for(double d:{-Half,-.001,0.,.001,Half})
        check(i*4096.+d,-i*4096.-d,d);
    for(int i=-CityPlan::Span;i<CityPlan::Span;++i)
        for(int j=-CityPlan::Span;j<CityPlan::Span;++j)
        {
            double x=CityPlan::North(i),y=CityPlan::East(j);
            for(int k=-36;k<36;++k)
                check(x+75.759*k,y-72.48*k,x*.00055+y*.002+345.*k);
        }
}
