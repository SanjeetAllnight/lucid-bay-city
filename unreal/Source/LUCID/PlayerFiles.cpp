#include "PlayerFiles.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <ShlObj.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace PlayerFiles
{
bool Review()
{
#if UE_BUILD_SHIPPING
    return false;
#else
    static const bool IsCheck=[](){
        TArray<FString> Tokens,Switches;
        FCommandLine::Parse(FCommandLine::Get(),Tokens,Switches);
        for(const auto& Arg:Switches)
            if(Arg.EndsWith(TEXT("Review")) || Arg.EndsWith(TEXT("Check")) || Arg.EndsWith(TEXT("Capture")) ||
               Arg==TEXT("SurveyTest") || Arg==TEXT("CityBaseline") || Arg==TEXT("SurveyRoute") ||
               Arg==TEXT("DistrictTour")) return true;
        return false;
    }();
    return IsCheck;
#endif
}

FString Path(const TCHAR* Name)
{
    if(Review())
    {
        static const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
            TEXT("CityReview")/FGuid::NewGuid().ToString());
        return Folder/Name;
    }
#if PLATFORM_WINDOWS
    const FString Root=FPlatformProcess::UserSettingsDir();
    if(Root.IsEmpty()) return FString();
    return Root/TEXT("LUCID/BayCity")/Name;
#else
    return FString(FPlatformProcess::UserHomeDir())/TEXT(".local/share/LUCID")/Name;
#endif
}
FString Pictures()
{
    if(Review()) return Path(TEXT("Photos"));
#if PLATFORM_WINDOWS
    // Pictures may have moved to a different drive or to OneDrive.
    PWSTR Folder=nullptr;
    const auto Result=::SHGetKnownFolderPath(FOLDERID_Pictures,KF_FLAG_DONT_VERIFY,nullptr,&Folder);
    FString Root;
    if(SUCCEEDED(Result) && Folder) Root=Folder;
    ::CoTaskMemFree(Folder);
    if(!Root.IsEmpty())
    {
        FPaths::NormalizeDirectoryName(Root);
        return Root/TEXT("LUCID");
    }
#endif
    return FString(FPlatformProcess::UserHomeDir())/TEXT("Pictures/LUCID");
}

bool Write(const FString& File,const FString& Text)
{
    auto& FS=IFileManager::Get();
    if(File.IsEmpty() || !FS.MakeDirectory(*FPaths::GetPath(File),true)) return false;
    const FString Temp=File+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".tmp");
    if(FFileHelper::SaveStringToFile(Text,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
    {
#if PLATFORM_LINUX
        // Same directory, same filesystem. FUnixPlatformFile uses rename()
        // and invalidates the engine's path cache, without deleting the
        // previous checkpoint before the replacement is ready.
        if(FPlatformFileManager::Get().GetPlatformFile().MoveFile(*File,*Temp)) return true;
#elif PLATFORM_WINDOWS
        // A failed rename must leave the previous checkpoint intact.
        if(::MoveFileExW(*Temp,*File,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) return true;
#else
        if(FS.Move(*File,*Temp,true)) return true;
#endif
    }
    FS.Delete(*Temp,false);
    return false;
}
bool ReadNumbers(const TCHAR* Name,const TCHAR* Header,int* Dest,int Count,bool& Found)
{
    FString File=Path(Name);
    auto& FS=IFileManager::Get();
    Found=FS.FileExists(*File);
    if(!Found) return true;
    TArray<FString> Rows;
    if(FS.FileSize(*File)>8192 || !FFileHelper::LoadFileToStringArray(Rows,*File) ||
        Rows.Num()!=Count+1 || Rows[0]!=Header) return false;
    for(int I=0;I<Count;I++)
    {
        const FString& Row=Rows[I+1];
        if(Row.Len()>10 || !LexTryParseString(Dest[I],*Row) || FString::FromInt(Dest[I])!=Row) return false;
    }
    return true;
}
bool SaveNumbers(const TCHAR* Name,const TCHAR* Header,const int* Values,int Count)
{
    FString Data=FString(Header)+TEXT("\n");
    for(int I=0;I<Count;I++) Data+=FString::FromInt(Values[I])+TEXT("\n");
    return Write(Path(Name),Data);
}
}
