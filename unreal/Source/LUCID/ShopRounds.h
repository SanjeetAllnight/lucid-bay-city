#pragma once
#include "CoreMinimal.h"
#include "Errands.h"

namespace Local
{
struct Counter
{
    const TCHAR *Shop,*Name,*Package,*Ask,*Thanks;
};
inline constexpr Counter Stores[]={
    {TEXT("CHROMA"),TEXT("Mika"),TEXT("Menu prints"),
     TEXT("I finished the new menus. Could you take them around the corner to Sparrow? Keep the ink dry."),
     TEXT("That's the last roll from the night market. I'll have the prints up by Friday.")},
    {TEXT("Sparrow"),TEXT("Ken"),TEXT("Film canister"),
     TEXT("I took a roll of street portraits after closing. Could you leave it at the photo lab?"),
     TEXT("Nice. You can actually read the specials from the pavement now.")},
    {TEXT("Barley & Rye"),TEXT("Nora"),TEXT("Brioche rolls"),
     TEXT("The diner ran through a whole tray at lunch. Can you get these rolls over to Milk Glass?"),
     TEXT("There's my tray. Just in time for the next batch.")},
    {TEXT("Milk Glass"),TEXT("Jules"),TEXT("Empty bread tray"),
     TEXT("I owe the bakery a tray. Would you mind taking it round the north side of the block?"),
     TEXT("Smell that butter. That's breakfast sorted.")},
    {TEXT("No. 8"),TEXT("Inez"),TEXT("Coffee samples"),
     TEXT("Civic wants a new house roast. Would you take two samples to the exchange desk?"),
     TEXT("They chose the dark roast again. I had a feeling.")},
    {TEXT("Civic"),TEXT("Dev"),TEXT("Signed coffee order"),
     TEXT("The order's signed. Could you drop it with Inez at the coffee bar across the square?"),
     TEXT("Brilliant. We'll try both with the morning crew.")},
    {TEXT("South Rail"),TEXT("Ren"),TEXT("Brake bracket"),
     TEXT("A bracket snapped on the yard trolley. Will you take the old one to Weld 09 for a match?"),
     TEXT("That weld should outlast the trolley. Thanks for bringing it back.")},
    {TEXT("Weld 09"),TEXT("Suri"),TEXT("Repaired bracket"),
     TEXT("The new bracket is cool enough to carry. Could you get it back to South Rail?"),
     TEXT("I can make a pattern from this. We'll keep a spare on the shelf.")},
    {TEXT("Pier Press"),TEXT("Eli"),TEXT("Bakery labels"),
     TEXT("Portside has a new sourdough. Can you bring the labels over to the bakehouse at the end of the quay?"),
     TEXT("A loaf for the crew! That's worth a whole morning at the press.")},
    {TEXT("Portside"),TEXT("Sal"),TEXT("Quay sourdough"),
     TEXT("The print crew always skips breakfast. Take them this loaf when you head up the quay."),
     TEXT("The blue ink came out beautifully. You can even see the tiny boats.")},
    {TEXT("Linden"),TEXT("Tess"),TEXT("Cargo bike key"),
     TEXT("The fruit shop's cargo bike is ready. Would you drop the spare key with Ari at Orchard?"),
     TEXT("Those apples are for the Saturday ride. You're welcome to join us.")},
    {TEXT("Orchard"),TEXT("Ari"),TEXT("Orchard apples"),
     TEXT("I set aside some apples for the cycling club. Could you carry them to Linden?"),
     TEXT("Perfect. The first crate goes out at dawn.")}
};
static_assert(UE_ARRAY_COUNT(Stores)==Count);
inline FVector Normal(int Id)
{
    const FVector N[]={{1,0,0},{0,1,0},{-1,0,0},{0,-1,0}};
    return N[Doors[Id].Face];
}
inline FVector Tangent(int Id) { auto N=Normal(Id);return FVector(-N.Y,N.X,0); }
inline FVector Centre(int Id) {auto& D=Doors[Id];return FVector(CityPlan::North(D.I),CityPlan::East(D.J),0);}
inline FVector Frontage(int Id,double Radial=2825.,double Shift=0.)
{
    auto& A=Doors[Id];
    return Centre(Id)+Normal(Id)*Radial+Tangent(Id)*
        (Shift+StreetPattern::EntryOffset(StreetPattern::Bays(A.I,A.J,A.Face)));
}
inline int DoorOn(int I,int J,int Face)
{
    for(int K=0;K<Count;++K)
        if(Doors[K].I==I && Doors[K].J==J && Doors[K].Face==Face) return K;
    return -1;
}
}

struct FShopRounds
{
    Local::Log Book;
    bool Directory=false,Recognised=false,Writable=true,SaveFailed=false;
    int Selected=0,Chat=-1,Guide=-1;
    float Gesture=0;
    FString Reply;
    // Probe the actual scene before making a counter available.
    bool Ready[Local::Count]={};
    class UTextRenderComponent* Hours[Local::Count]={};
    int ShownHour=-1;
    FVector Clerk[Local::Count]{}, Approach[Local::Count]{};
    int Target() const {return Local::Valid(Book.Parcel)?Book.Target():Guide;}
    bool Active() const {return Directory || Chat>=0;}
    mutable Roads::Directions Route;
    mutable int Routed=-1;
    FString File;
    void Load();
    void Save();
    void Discover(int Stop);
};
