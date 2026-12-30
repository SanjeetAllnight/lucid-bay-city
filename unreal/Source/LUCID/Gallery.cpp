#include "Survey.h"
#include "Pedestrians.h"
#include "CityLife.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Controller.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
FVector Hall(double Along,double Across,double H)
{
    FVector P(PrintArcade::North+Along,PrintArcade::East+Across,H);
    P.Z+=.00055*P.X+.002*P.Y;
    return P;
}
}

void ASurveyWalker::InstallGallery()
{
    using namespace PrintArcade;
    PaperMaster=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BayCity_04/Materials/M_GalleryPrint.M_GalleryPrint"));
    // Local cones keep light off the flats overhead and out of traffic.
    auto Spot=[&](FVector P,FVector Aim,float Lumens,float Cone,float Radius,float Distance){
        auto* Light=NewObject<USpotLightComponent>(this);
        Light->SetAbsolute(true,true,true);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetWorldLocationAndRotation(P,(Aim-P).Rotation());
        Light->SetLightColor(FLinearColor(1.,.74,.49));
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetIntensity(Lumens);
        Light->SetCastShadows(false);
        Light->SetSourceRadius(23);
        Light->SetSpecularScale(.2f);
        Light->SetAttenuationRadius(Radius);
        Light->SetInnerConeAngle(Cone*.45f);
        Light->SetOuterConeAngle(Cone);
        Light->SetMaxDrawDistance(Distance);
        Light->SetMaxDistanceFadeRange(570.);
        Light->RegisterComponent();
    };
    auto Label=[&](FVector Place,FVector Normal,double Size,const FString& Text,float Range){
        auto* Sign=NewObject<UTextRenderComponent>(this);
        Sign->SetAbsolute(true,true,true);
        Sign->SetWorldLocationAndRotation(Place,Normal.Rotation());
        Sign->SetWorldSize(Size);
        Sign->SetHorizontalAlignment(EHTA_Center);
        Sign->SetVerticalAlignment(EVRTA_TextCenter);
        Sign->SetTextRenderColor(FColor(255,226,167));
        Sign->SetText(FText::FromString(Text));
        Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Sign->SetCastShadow(false);
        Sign->SetCullDistance(Range);
        Sign->RegisterComponent();
    };
    for(double Side:{-1.,1.})
    {
        Label(Hall(Side*(End+53),0,365),FVector(Side,0,0),31,
              TEXT("P R I N T    G A L L E R Y"),7200);
        Label(Hall(Side*(End+53),0,334),FVector(Side,0,0),12,
              Side<0?TEXT("CHROMA     /     PASSAGE TO BARLEY & RYE"):TEXT("EAST MARKET     /     PASSAGE TO CHROMA"),5500);
        Spot(Hall(Side*(End+215),0,402),Hall(Side*End,0,314),382.,60.,426.,6500.);
    }
    for(int N=-2;N<=2;N++)
        Spot(Hall(N*1010,0,312),Hall(N*1010,0,15),672.,68.,632.,3460.);
    for(int K=0;K<Chroma::Count;++K)
    {
        const double Side=Wall(K);
        const int No=(K+2)%4+1;
        const FVector N(0,-Side,0);
        Label(Hall(Station(K),Side*(Width-18.5),88),N,12.5,
            FString::Printf(TEXT("%02d     /     %s"),No,Chroma::Names[K]),1950);
        // This engraved invitation is just behind the photographed paper.
        Label(Hall(Station(K),Side*(Width-16.7),185),N,28,FString(Chroma::Names[K]),2050);
        Label(Hall(Station(K),Side*(Width-16.7),143),N,11,TEXT("YOUR PHOTOGRAPH HERE"),2050);
        Spot(Hall(Station(K),Side*57,319),Hall(Station(K),Side*Mount,Centre),197.,49.,472.,3500.);
    }
    if(!PaperMaster)
    {
        UE_LOG(LogTemp,Warning,TEXT("LUCID GALLERY missing print material"));
        return;
    }
    GalleryPanels=NewObject<UProceduralMeshComponent>(this);
    GalleryPanels->SetAbsolute(true,true,true);
    GalleryPanels->SetWorldLocation(Hall(0,0,0));
    GalleryPanels->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GalleryPanels->SetCanEverAffectNavigation(false);
    GalleryPanels->SetCastShadow(false);
    GalleryPanels->SetCullDistance(5500);
    GalleryPanels->RegisterComponent();
}

void ASurveyWalker::RefreshGallery()
{
    using namespace PrintArcade;
    const FVector P=GetActorLocation();
    const bool Near=Nearby(P.X,P.Y) && P.Z<1200.;
    if(!Near)
    {
        // Hysteresis at the entrances. Release the four previews together.
        if(InGalleryRange && (FMath::Abs(P.X-North)>End+1720. || FMath::Abs(P.Y-East)>2210. || P.Z>1700.))
        {
            InGalleryRange=false;
            GalleryPanels->ClearAllMeshSections();
            for(int K=0;K<Chroma::Count;++K)
            {
                GalleryPanels->SetMaterial(K,nullptr);
                if(!Photo.Sheet) Prints[K]=nullptr;
            }
            Mounted=0;
        }
        return;
    }
    if(!InGalleryRange)
    {
        InGalleryRange=true;
        if(!Photo.Active) Photo.ReadAlbum();
        LoadPrints();
    }
    for(int K=0;K<Chroma::Count;K++)
    {
        if((Mounted&(1<<K)) || !Prints[K]) continue;
        const double Aspect=double(Prints[K]->GetSizeX())/FMath::Max(1,Prints[K]->GetSizeY());
        const double W=FMath::Min(PaperWidth,PaperHeight*Aspect),H=W/Aspect;
        const double Side=Wall(K);
        const FVector Mid=Hall(Station(K),Side*Mount,Centre)-GalleryPanels->GetComponentLocation();
        const FVector Across(Side*W*.5,0,0),Up(0,0,H*.5);
        const TArray<FVector> V={Mid-Across-Up,Mid+Across-Up,Mid-Across+Up,Mid+Across+Up};
        const TArray<FVector2D> UV={{1,1},{0,1},{1,0},{0,0}};
        GalleryPanels->CreateMeshSection(K,V,{0,2,1,1,2,3},{},UV,{},{},false);
        auto* Paper=UMaterialInstanceDynamic::Create(PaperMaster,this);
        Paper->SetTextureParameterValue(TEXT("Artwork"),Prints[K]);
        GalleryPanels->SetMaterial(K,Paper);
        Mounted|=1<<K;
    }
}

bool ASurveyWalker::Showing() const
{
    return Life && PrintArcade::Showing(Life->Clock.Hour);
}

int ASurveyWalker::ClosestPrint() const
{
    const FVector P=GetActorLocation();
    if(!FreeRoam || Driven>=0 || Ride.Active() || Seat.Active() || bDroneMode || Photo.Active ||
       !PrintArcade::Inside(P.X,P.Y)) return -1;
    for(int K=0;K<Chroma::Count;++K)
    {
        const double D=PrintArcade::Mount-(P.Y-PrintArcade::East)*PrintArcade::Wall(K);
        if(D<390. && FMath::Abs(P.X-PrintArcade::North-PrintArcade::Station(K))<218.) return K;
    }
    return -1;
}

bool ASurveyWalker::VisitGallery()
{
    for(double Side:{0.,90.,-90.})
    {
        FVector P=Hall(-PrintArcade::End-278.,Side,15.);
        P.Z=ActiveGround(P);
        if(Blocked(P) || (Pedestrians && Pedestrians->InPath(P,FVector::ForwardVector,34,34))) continue;
        ResetWalk();
        CityMap=false;
        PinnedStop=-1;
        HideUI=false;
        SetActorLocation(P);
        Controller->SetControlRotation(FRotator(0,0,0));
        FootYaw=0;
        MouseWarmup=2;
        UpdateAvatar(0);
        SetStatusHint(Showing()?TEXT("Night Edition   ·   Show four photos to take home a print."):
            TEXT("Print Gallery   ·   Night Edition runs from 18:00 to 22:00."),4.5f);
        return true;
    }
    return false;
}
