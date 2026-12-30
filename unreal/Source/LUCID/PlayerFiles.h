#pragma once
#include "CoreMinimal.h"

// All builds share the same player data, except scripted development checks.
namespace PlayerFiles
{
bool Review();
FString Path(const TCHAR* Name);
FString Pictures();
bool Write(const FString& File,const FString& Text);
bool ReadNumbers(const TCHAR* Name,const TCHAR* Header,int* Dest,int Count,bool& Found);
bool SaveNumbers(const TCHAR* Name,const TCHAR* Header,const int* Values,int Count);
}
