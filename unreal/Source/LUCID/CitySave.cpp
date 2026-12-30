#include "Survey.h"
#include "CityLife.h"
#include "Districts.h"
#include "PlayerFiles.h"
#include "Engine/Engine.h"
#include "GameFramework/Controller.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
constexpr const TCHAR *BookFile=TEXT("city-book.txt"),*BookTag=TEXT("BAY CITY 1");
constexpr const TCHAR *NotesFile=TEXT("signal-lost.txt"),*NotesTag=TEXT("SIGNAL LOST 1");
constexpr const TCHAR *PrefsFile=TEXT("preferences.txt"),*PrefsTag=TEXT("OPTIONS 1");
template<class State>
bool ReadRecord(const TCHAR* File,const TCHAR* Header,State& Destination)
{
    bool Found=false;
    State Attempt;
    if(!PlayerFiles::ReadNumbers(File,Header,Attempt.Values.data(),Attempt.Values.size(),Found)) return false;
    if(!Found) return true;
    if(!Attempt.Valid()) return false;
    Destination=Attempt;
    return true;
}
template<class State>
void SaveRecord(const TCHAR* File,const TCHAR* Header,const State& NewState,State& Previous,bool& Failed)
{
    if(NewState.Values==Previous.Values && !Failed) return;
    Failed=!PlayerFiles::SaveNumbers(File,Header,NewState.Values.data(),NewState.Values.size());
    if(!Failed) Previous=NewState;
}
}

void ASurveyWalker::PrepareFront()
{
    using namespace CityBook;
    const TCHAR* Args=FCommandLine::Get();
    if(!Life || !Motion || !Pedestrians) return;
#if !UE_BUILD_SHIPPING
    if(PlayerFiles::Review() && !FParse::Param(Args,TEXT("FrontReview"))) return;
#endif
    Front.Enabled=true;
    Front.Title=!FParse::Param(Args,TEXT("QuickStart"));
    Front.Page=Front.Title?ECityPage::Main:ECityPage::Off;
    Front.BookReadable=ReadRecord(BookFile,BookTag,Front.Book);
    Front.BookFailed=!Front.BookReadable;
    Front.StoredBook=Front.Book;
    Front.OptionsReadable=ReadRecord(PrefsFile,PrefsTag,Front.Preferences);
    Front.OptionsFailed=!Front.OptionsReadable;
    if(FParse::Param(Args,TEXT("BayLight"))) Front.Preferences[Options::Graphics]=1;
    if(FParse::Param(Args,TEXT("FixedHighDetail")) && !PlayerFiles::Review()) Front.Preferences[Options::Graphics]=2;
    Front.StoredOptions=Front.Preferences;

    bool Found=false;
    auto& Notes=Front.StoredNotes.Values;
    Front.NotesReadable=PlayerFiles::ReadNumbers(NotesFile,NotesTag,Notes.data(),Notes.size(),Found);
    if(Front.NotesReadable && Found)
    {
        Front.NotesReadable=Front.StoredNotes.Restore(Mission);
        if(Front.NotesReadable) SyncMissionVisuals();
    }
    Front.NotesFailed=!Front.NotesReadable;
    auto& B=Front.Book;
    // Migrate personal bests in place without writing back into the install.
    if(!PlayerFiles::Review()) for(int I=0;I<Areas;I++)
    {
        const FString Old=FPaths::ProjectSavedDir()/FString::Printf(TEXT("StreetCircuit%d.txt"),I);
        FString Text;
        float Time=0.f;
        if(IFileManager::Get().FileSize(*Old)>0 && IFileManager::Get().FileSize(*Old)<32 &&
            FFileHelper::LoadFileToString(Text,*Old) && LexTryParseString(Time,*Text) &&
            FMath::IsFinite(Time) && Time>0.f && Time<=86400.f)
            B.Record(I,FMath::RoundToInt32(Time*1000.f));
    }
    Photo.ReadAlbum();
    if(Photo.Collected()==Chroma::Count) B.Award(CityBook::Prints);
    if(Shops.Book.Done) B.Award(Parcels);
    if(WillowGame.Best[0] || WillowGame.Best[1]) B.Award(Goals);
    if(Mission.Decision!=SignalLost::DispatchPriority::None) B.Award(Dispatch);
    if(!B.Stamped(Edition))
    {
        TArray<FString> Posters;
        IFileManager::Get().FindFiles(Posters,*(Photo.Directory/TEXT("Night-Edition-*.png")),true,false);
        for(const auto& Name:Posters)
            if(IFileManager::Get().FileSize(*(Photo.Directory/Name))>0) {B.Award(Edition);break;}
    }
    GarageModel=B[Log::Model];
    FinishIndex=B[Log::Paint];
    ThirdPerson=!B[Log::FirstPerson];
    ResetWalk();
    if(Front.Title)
    {
        Life->Clock.Hour=18.25;
        WeatherMode=3;
        Rain=.26f;
    }
    else
    {
        Front.Title=true;
        LeaveFront();
    }
    // The editor profile can intentionally request different lighting.
    if(!GIsEditor || FParse::Param(Args,TEXT("FrontReview"))) ApplyGraphics();
    ApplyAudio();
    if(!GIsEditor && !PlayerFiles::Review() && !FParse::Param(Args,TEXT("windowed")) &&
       !FParse::Param(Args,TEXT("fullscreen")) && !FParse::Param(Args,TEXT("RenderOffscreen")))
        ApplyScreen();
    UE_LOG(LogTemp,Display,TEXT("LUCID player book loaded=%d notes=%d stamps=%d"),B[Log::Played],int(Found),B[Log::Stamps]);
}

void ASurveyWalker::Stamp(CityBook::Page Page,bool Notify)
{
    if(!Front.Enabled || Front.Book.Stamped(Page)) return;
    Front.Book.Award(Page);
    if(Notify)
    {
        Front.LastAward=int(Page);
        Front.AwardTime=5.f;
    }
}

void ASurveyWalker::SaveProgress(float Dt,bool Force)
{
    using namespace CityBook;
    if(!Front.Enabled || !Life) return;
    Front.SinceSave+=Dt;
    Front.SinceFail=FMath::Max(0.f,Front.SinceFail-Dt);
    if(Front.SinceFail>0 && !Force) return;
    if(Front.OptionsReadable && (Force || Front.Page!=ECityPage::Options))
        SaveRecord(PrefsFile,PrefsTag,Front.Preferences,Front.StoredOptions,Front.OptionsFailed);
    if(Front.OptionsFailed && Front.OptionsReadable) Front.SinceFail=5.f;
    if(Front.Title) return;
    auto& B=Front.Book;
    if(Mission.Decision!=SignalLost::DispatchPriority::None) Stamp(Dispatch);
    if(Shops.Book.Done) Stamp(Parcels);
    // Buttons, completed objectives and the mission state commit immediately.
    // Walking coordinates are coalesced into a single periodic checkpoint.
    if(Front.NotesReadable)
        SaveRecord(NotesFile,NotesTag,FieldNotes::From(Mission),Front.StoredNotes,Front.NotesFailed);
    if(!Front.BookReadable) return;
    const FVector P=GetActorLocation();
    const bool OnFoot=Driven<0 && !Seat.Active() && !bDroneMode && !Ride.Active() && JumpZ<=1. &&
        !WillowGame.Game.Active() && !Shops.Active();
    if(OnFoot && !Front.Open()) B[Log::Visited]|=1<<Districts::Zone(P);
    B[Log::Model]=GarageModel;
    B[Log::Paint]=FinishIndex;
    B[Log::FirstPerson]=!ThirdPerson;
    if(Force || Front.SinceSave>=20 || B.Values!=Front.StoredBook.Values || !B[Log::Played])
    {
        if(OnFoot && !Blocked(P))
        {
            B[Log::X]=FMath::RoundToInt32(P.X);
            B[Log::Y]=FMath::RoundToInt32(P.Y);
            B[Log::Facing]=(FMath::RoundToInt32(FRotator::NormalizeAxis(GetControlRotation().Yaw))+360)%360;
        }
        B[Log::Minute]=FMath::Clamp(int(Life->Clock.Hour*60.),0,1439);
        B[Log::Weather]=WeatherMode;
        B[Log::Played]=1;
        Front.SinceSave=0;
        if(B.Valid()) SaveRecord(BookFile,BookTag,B,Front.StoredBook,Front.BookFailed);
        else Front.BookFailed=true;
    }
    if((Front.BookFailed && Front.BookReadable) || (Front.NotesFailed && Front.NotesReadable)) Front.SinceFail=5.f;
}

void ASurveyWalker::EndPlay(const EEndPlayReason::Type Reason)
{
    SaveProgress(0.f,true);
    Super::EndPlay(Reason);
}

void ASurveyWalker::SavePass()
{
    if(!Front.Postcard.IsEmpty() || FScreenshotRequest::IsScreenshotRequested()) return;
    const FString Folder=PlayerFiles::Pictures();
    if(!IFileManager::Get().MakeDirectory(*Folder,true))
    {
        Front.Tell(TEXT("Could not open Pictures / LUCID. Check folder permissions."));
        return;
    }
    const FString ID=FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S-"))+FGuid::NewGuid().ToString().Right(8);
    Front.Postcard=Folder/(TEXT("City-Pass-")+ID+TEXT(".png"));
    FScreenshotRequest::RequestScreenshot(Front.Postcard,false,false);
}

void ASurveyWalker::CheckPass()
{
    if(Front.Postcard.IsEmpty() || FScreenshotRequest::IsScreenshotRequested()) return;
    if(IFileManager::Get().FileSize(*Front.Postcard)>0)
    {
        Front.Tell(TEXT("City pass saved to Pictures / LUCID"));
        PlayCue(EMissionCue::StampPress);
    }
    else Front.Tell(TEXT("Could not save the pass. Check free space and folder permissions."));
    Front.Postcard.Reset();
}
