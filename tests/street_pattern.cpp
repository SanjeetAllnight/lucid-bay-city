#include "../unreal/Source/LUCID/StreetPattern.h"
#include "../unreal/Source/LUCID/PrintArcade.h"
#include <cassert>
#include <set>

int main()
{
    using namespace StreetPattern;
    constexpr int Subjects[]={0,6,3,4},Addresses[]={712,570,721,557};
    for(int K=0;K<4;++K)
    {
        const int Count=Bays(MarketRow,MarketColumn,K);
        const auto Entry=Side(MarketRow,MarketColumn,K);
        assert(Entry.Address==Addresses[K] && Entry.Shop(Count/2)==Subjects[K]);
        assert(MarketSubject(Entry.Shop(Count/2)));
        assert(WallLength/Count-86.>=ShopWidth);
        assert(EntryOffset(Count)==(Count%2==0?WallLength/(2*Count):0.));
        assert(DoorInset(MarketRow,MarketColumn,K)==72.);
        assert(PrintArcade::Bay(K)!=Count/2);
    }
    // A continuous public walk through the storey. Keep the shopfronts to
    // either side of the aperture solid and leave clearance around frames.
    namespace Gallery=PrintArcade;
    assert(!Gallery::Showing(17.99) && Gallery::Showing(18.) && Gallery::Showing(21.99) && !Gallery::Showing(22.));
    for(int X=-2790;X<=2790;X+=15)
        assert(Gallery::Walk(Gallery::North+X,Gallery::East) &&
               !Gallery::Walk(Gallery::North+X,Gallery::East+Gallery::Width));
    for(int K=0;K<4;K++)
    {
        const double X=Gallery::North+Gallery::Station(K);
        assert(Gallery::Inside(X,Gallery::East+Gallery::Wall(K)*118.));
        assert(!Gallery::Walk(X,Gallery::East+Gallery::Wall(K)*Gallery::Mount));
    }
    int Masks[5]{};
    std::set<unsigned> Seeds;
    for(int I=-CityPlan::Span;I<CityPlan::Span;++I)
        for(int J=-CityPlan::Span;J<CityPlan::Span;++J)
            for(int K=0;K<4;++K)
            {
                auto F=Side(I,J,K);
                assert(DoorInset(I,J,K)>=36. && DoorInset(I,J,K)<=72.);
                assert(F.Address>=100 && F.Address<=999);
                assert(F.Address%2==K/2 && Seeds.insert(F.Seed).second);
                assert(F.Address<Side(I+(K&1),J+1-(K&1),K).Address);
                int Mask=0;
                for(int Bay=0;Bay<8;++Bay)
                {
                    int Id=F.Shop(Bay);
                    assert(Id/8==F.Area && F.Poster(Bay)>=0 && F.Poster(Bay)<8);
                    assert(F.Room(Bay)>=0 && F.Room(Bay)<8);
                    if(Id==32 || Id==36) assert(F.Room(Bay)==4); // Food markets
                    if(Id==5 || Id==33) assert(F.Room(Bay)==5);  // Music and books
                    if(Id==10 || F.Area==2) assert(F.Room(Bay)==3);
                    assert(Id==Side(I,J,K).Shop(Bay));
                    Mask|=1<<(Id%8);
                    Masks[F.Area]|=1<<F.Poster(Bay);
                }
                assert(Mask==255);
            }
    for(int Mask:Masks) assert(Mask);
}
