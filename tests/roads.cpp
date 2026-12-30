#include "../unreal/Source/LUCID/RoadNetwork.h"
#include <cassert>
#include <cstdio>
int main()
{
    using namespace Roads;
    for(bool Foot:{false,true}) for(Node Target:Hubs)
    {
        Directions R;
        R.Build(Target,Foot);
        for(int I=0;I<Count;I++)
        {
            Node A=FromIndex(I);
            assert(A.Valid() && A.Index()==I);
            if(!Foot && Quay(A) && !Bridge(A)) { assert(R.Steps[I]<0); continue; }
            assert(R.Steps[I]>=0);
            if(I==Target.Index()) continue;
            int J=R.Next[I];
            assert(J>=0 && R.Steps[J]+1==R.Steps[I]);
            bool Linked=false;
            for(int D=0;D<4;D++)
            {
                if(!Link(A,D,Foot)) continue;
                Node B=A.Next(D);
                assert(Link(B,(D+2)%4,Foot));
                Linked|=B.Index()==J;
                for(int S=0;S<=Pitch;S+=100)
                {
                    auto P=Lane(A,D,S);
                    assert(!Southbank::OpenWater(P.X,P.Y));
                }
            }
            assert(Linked);
        }
    }
    int Turns=0;
    for(int Id=0;Id<Count;Id++)
    {
        Node A=FromIndex(Id);
        if(Ramps(A))
        {
            assert(CurbRise(A.X()+1120,A.Y()+720)==0);
            assert(CurbRise(A.X()+1120,A.Y()+900)==15);
        }
        for(int In=0;In<4;In++) for(int Out=0;Out<4;Out++)
        {
            if(!Allowed(A,In,Out)) continue;
            Turns++;
            auto Exit=Lane(A,Out,1340);
            for(int S=0;S<=40;S++)
            {
                auto P=Connector(A,In,Out,S/40.);
                assert(!Southbank::OpenWater(P.X,P.Y));
                assert(std::abs(P.X)<=Limit && std::abs(P.Y)<=Limit);
                if(S==40) assert(P.X==Exit.X && P.Y==Exit.Y);
            }
        }
    }
    for(auto Hub:Hubs) for(bool Taxi:{false,true}) for(int Slot:{0,1})
        for(int S=-20;S<=20;S++)
        {
            auto P=Berth(Hub,Taxi,Slot,S/20.);
            assert(std::abs(P.Y-Hub.Y())<=553 && P.X>Hub.X()+1340 && P.X<Hub.X()+Pitch-1340);
            assert(!Southbank::OpenWater(P.X,P.Y));
        }
    std::printf("%d junction movements checked.\n",Turns);
    Directions R;
    R.Build(Hubs[3],true);
    Node Yard=Hubs[2];
    assert(R.Join(Yard.X()-3020,Yard.Y()+310)==Yard.Next(2).Index());
    assert(R.Join(Yard.X()+980,Yard.Y()+1100)==Yard.Index());
    std::puts("All five hubs reachable by foot and road. Inlet links clear.");
}
