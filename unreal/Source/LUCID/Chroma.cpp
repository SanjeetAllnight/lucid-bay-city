#include "Chroma.h"
#include "Survey.h"
#include "PlayerFiles.h"
#include "Async/Async.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Controller.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "ProceduralMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

struct FPrintJob
{
    FString File;
    TFuture<FImage> Decode;
};

namespace Chroma
{
FString Prefix(int Face)
{
    return Face<0 ? TEXT("Bay-City-") :
        FString::Printf(TEXT("East-Market-%s-%s-"),Sides[Face],Keys[Face]);
}

bool WithinFrame(int Face,FVector Eye,FRotator Aim,float Fov,double Aspect)
{
    const FVector Delta=Sign(Face)-Eye;
    const double Distance=Delta.Size();
    if(Distance>3300. || -(Delta|Normal(Face))<Distance*.51) return false;
    const double Horizontal=FMath::Tan(FMath::DegreesToRadians(Fov*.5));
    const double Vertical=Horizontal/Aspect;
    const FVector Local=Aim.UnrotateVector(Delta);
    // Leave room around the subject for the player to compose a wider scene.
    if(Local.X<=0. || FMath::Abs(Local.Y)>Local.X*Horizontal*.64 ||
       FMath::Abs(Local.Z)>Local.X*Vertical*.66) return false;
    const FVector Across=Normal((Face+1)%Count)*(StreetPattern::ShopWidth*.5);
    const FVector Up(0,0,StreetPattern::FasciaHeight*.5);
    double MinX=1.,MaxX=-1.;
    for(const double U:{-1.,1.}) for(const double V:{-1.,1.})
    {
        const FVector Corner=Aim.UnrotateVector(Delta+U*Across+V*Up);
        if(Corner.X<=0.) return false;
        const double X=Corner.Y/(Corner.X*Horizontal);
        if(FMath::Abs(X)>.96 || FMath::Abs(Corner.Z)>Corner.X*Vertical*.96) return false;
        MinX=FMath::Min(MinX,X);
        MaxX=FMath::Max(MaxX,X);
    }
    return MaxX-MinX>=.18; // at least 9% of the image width
}
}

void FPhotoWalk::ReadAlbum()
{
    if(Directory.IsEmpty()) Directory=PlayerFiles::Pictures();
    auto& Files=IFileManager::Get();
    // Only this series participates in the contact sheet. Retakes keep
    // the previous full-resolution file, and the newest one gets the slot.
    TArray<FString> Names;
    Files.FindFiles(Names,*(Directory/TEXT("East-Market-*.png")),true,false);
    Names.Sort();
    for(int K=0;K<Chroma::Count;++K)
    {
        Prints[K].Reset();
        const FString Start=Chroma::Prefix(K);
        for(int I=Names.Num()-1;I>=0;--I)
        {
            if(!Names[I].StartsWith(Start)) continue;
            const FString File=Directory/Names[I];
            if(Files.FileSize(*File)>0) { Prints[K]=File; break; }
        }
    }
}

void ASurveyWalker::SetPhotoMode(bool Enable)
{
    if(Photo.Active==Enable) return;
    Photo.Active=Enable;
    Photo.Sheet=false;
    Photo.EditionTime=-1;
    Photo.Framed=-1;
    Photo.NoticeTime=0;
    bScanning=false;
    CameraDistance=0.;
    if(Enable)
    {
        Photo.RestoreHidden=HideUI;
        HideUI=false;
        if(!InGalleryRange) Photo.ReadAlbum();
        Photo.Fov=56;
    }
    else
    {
        HideUI=Photo.RestoreHidden;
        if(!InGalleryRange) for(auto& Texture:Prints) Texture=nullptr;
    }
    UpdateAvatar(0);
}

// Choose a clear position on the opposite pavement, facing the real sign.
bool ASurveyWalker::VisitShop(int Face)
{
    const FVector Sign=Chroma::Sign(Face);
    const FVector Normal=Chroma::Normal(Face);
    const FVector Along=Chroma::Normal((Face+1)%Chroma::Count);
    for(double Depth:{2120.,2240.,2050.}) for(double Offset:{0.,240.,-240.,480.,-480.,750.,-750.})
    {
        FVector P=Sign+Normal*Depth+Along*Offset;
        P.Z=ActiveGround(P);
        const FVector Eye=P+FVector(0,0,174);
        if(Blocked(P) || !HasLineOfSight(Eye,Sign)) continue;
        ResetWalk();
        CityMap=false;
        PinnedStop=-1;
        SetActorLocation(P);
        Controller->SetControlRotation((Sign-Eye).Rotation());
        SetPhotoMode(true);
        return true;
    }
    return false;
}

int ASurveyWalker::FrameShop() const
{
    if(LastSize.X<=0 || LastSize.Y<=0) return -1;
    const FVector Eye=GetActorLocation()+FVector(0,0,174);
    if(FVector::DistSquared2D(Eye,Chroma::Center())>FMath::Square(6600.)) return -1;
    for(int K=0;K<Chroma::Count;++K)
    {
        if(!Chroma::WithinFrame(K,Eye,GetControlRotation(),Photo.Fov,double(LastSize.X)/LastSize.Y)) continue;
        const FVector Sign=Chroma::Sign(K);
        if(PhotoSightline(Eye,Sign)) return K;
    }
    return -1;
}

void ASurveyWalker::TakePhoto()
{
    if(!Photo.PendingFile.IsEmpty() || FScreenshotRequest::IsScreenshotRequested()) return;
    if(!IFileManager::Get().MakeDirectory(*Photo.Directory,true))
    {
        Photo.Tell(TEXT("Could not open the photo folder. Check write access."));
        return;
    }
    const bool Edition=Photo.EditionTime>=0;
    Photo.PendingFace=Edition?Chroma::EditionShot:Photo.Framed;
    const FString Stamp=FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S-%s"));
    const FString Prefix=Edition?FString(TEXT("Night-Edition-")):Chroma::Prefix(Photo.PendingFace);
    const FString Name=Prefix+Stamp+TEXT("-")+FGuid::NewGuid().ToString().Right(8);
    Photo.PendingFile=Photo.Directory/(Name+TEXT(".png"));
    if(!Edition) PlayCue(EMissionCue::Shutter);
    FScreenshotRequest::RequestScreenshot(Photo.PendingFile,false,false);
}

void ASurveyWalker::FinishPhoto()
{
    // The task graph can service callbacks while the renderer is flushing
    // work. Upload at most one preview from a regular gameplay tick instead.
    for(int K=0;K<Chroma::Count;K++)
    {
        auto& Job=Photo.Loading[K];
        if(!Job || !Job->Decode.IsReady()) continue;
        if((!Photo.Active && !InGalleryRange) || Photo.Prints[K]!=Job->File)
        {
            Job.Reset();
            if(Photo.Sheet || InGalleryRange) LoadPrints();
            continue;
        }
        auto Small=Job->Decode.Get();
        Job.Reset();
        if(Small.RawData.IsEmpty()) {Photo.Prints[K].Reset();continue;}
        auto* Preview=UTexture2D::CreateTransient(Small.SizeX,Small.SizeY,PF_B8G8R8A8,NAME_None,Small.RawData);
        if(!Preview) continue;
        Preview->NeverStream=true;
        Preview->Filter=TF_Bilinear;
        Preview->UpdateResource();
        Prints[K]=Preview;
        break;
    }
    if(Photo.PendingFile.IsEmpty() || FScreenshotRequest::IsScreenshotRequested()) return;
    const int K=Photo.PendingFace;
    FString File=MoveTemp(Photo.PendingFile);
    Photo.PendingFace=-1;
    if(IFileManager::Get().FileSize(*File)<=0)
    {
        Photo.Tell(TEXT("Photo could not be saved. Check free space and write access."));
        UE_LOG(LogTemp,Warning,TEXT("CHROMA could not save %s"),*File);
        return;
    }
    if(K==Chroma::EditionShot)
    {
        Stamp(CityBook::Edition);
        Photo.Tell(TEXT("Edition saved   ·   Pictures / LUCID"),3.5f);
        PlayCue(EMissionCue::ShopBell);
        return;
    }
    if(K<0) { Photo.Tell(TEXT("Photo saved   ·   Pictures / LUCID")); return; }
    const bool Retake=!Photo.Prints[K].IsEmpty();
    Photo.Prints[K]=File;
    if(Photo.Collected()==Chroma::Count) Stamp(CityBook::Prints);
    Prints[K]=nullptr;
    if(Mounted&(1<<K))
    {
        Mounted&=~(1<<K);
        GalleryPanels->ClearMeshSection(K);
        GalleryPanels->SetMaterial(K,nullptr);
    }
    if(InGalleryRange) LoadPrints();
    if(!Retake && Photo.Collected()==Chroma::Count)
        Photo.Tell(TEXT("All four prints are on show   ·   M then G to visit the gallery"),5.f);
    else
        Photo.Tell(FString::Printf(TEXT("%s   ·   %s"),Chroma::Names[K],Retake?TEXT("New print saved"):TEXT("Added to the series")));
}

void ASurveyWalker::LoadPrints()
{
    // Only decode small previews for the sheet or the nearby gallery.
    // The original image and its CPU buffer never stay resident during play.
    for(int K=0;K<Chroma::Count;++K)
    {
        if(Photo.Prints[K].IsEmpty() || Prints[K] || Photo.Loading[K]) continue;
        auto& Job=Photo.Loading[K];
        Job=MakeShared<FPrintJob>();
        const FString File=Photo.Prints[K];
        Job->File=File;
        Job->Decode=Async(EAsyncExecution::ThreadPool,[File]()
        {
            FImage Source,Small;
            if(FImageUtils::LoadImage(*File,Source) && Source.SizeX>0 && Source.SizeY>0)
            {
                const double Ratio=FMath::Min(768./Source.SizeX,480./Source.SizeY);
                Source.ResizeTo(Small,FMath::Max(1,int(Source.SizeX*Ratio)),FMath::Max(1,int(Source.SizeY*Ratio)),
                    ERawImageFormat::BGRA8,EGammaSpace::sRGB);
            }
            return Small;
        });
    }
}
