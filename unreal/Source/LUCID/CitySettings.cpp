#include "Survey.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

namespace
{
template<typename Type>
void SetGameValue(const TCHAR* Name,Type Value)
{
    if(auto* CVar=IConsoleManager::Get().FindConsoleVariable(Name))
        CVar->Set(Value,ECVF_SetByConsole);
}
}

void ASurveyWalker::ApplyAudio()
{
    using Pref=CityBook::Options;
    if(auto* Audio=GetWorld()->GetAudioDeviceRaw())
    {
        const float Knob=Front.Preferences[Pref::Volume]*.1f;
        const float Gain=Knob*Knob*(Front.Title?.62f:Front.Open()?.28f:1.f);
        Audio->SetTransientPrimaryVolume(Gain);
    }
}

void ASurveyWalker::ReadLook(APlayerController* PC,float& X,float& Y)
{
    X=Y=0.f;
    PC->GetInputMouseDelta(X,Y);
    if(MouseWarmup>0)
    {
        MouseWarmup--;
        if(FMath::Abs(X)+FMath::Abs(Y)>300.f) X=Y=0.f;
    }
    if(!Front.Enabled) return;
    using Pref=CityBook::Options;
    const float Gain=Front.Preferences[Pref::Look]*.1f;
    X*=Gain;
    Y*=Front.Preferences[Pref::Invert]?-Gain:Gain;
}

void ASurveyWalker::ApplyScreen()
{
    using Pref=CityBook::Options;
    if(GIsEditor || !GEngine) return;
    auto* Settings=GEngine->GetGameUserSettings();
    if(!Settings) return;
    const auto Desktop=Settings->GetDesktopResolution();
    if(Desktop.X<=0 || Desktop.Y<=0) return;
    int Index=Front.Preferences[Pref::Screen];
    const int Width=Pref::Widths[Index];
    const FIntPoint Output=Index?FIntPoint(Width,Width*9/16):Desktop;
    if(Index && (Output.X>Desktop.X || Output.Y>Desktop.Y))
    {
        Front.Preferences[Pref::Screen]=0;
        Front.Tell(TEXT("That window exceeds the desktop. Using borderless instead."));
        ApplyScreen();
        return;
    }
    const auto Mode=Index?EWindowMode::Windowed:EWindowMode::WindowedFullscreen;
    UGameUserSettings::RequestResolutionChange(Output.X,Output.Y,Mode,false);
    MouseWarmup=3;
}

// The shipping executable must also work when started without a shell or
// console. Mirror the laptop preset here before the first rendered frame.
void ASurveyWalker::ApplyGraphics()
{
    using Pref=CityBook::Options;
    const auto& Options=Front.Preferences;
    const bool Fast=Options[Pref::Graphics]==1,Quality=Options[Pref::Graphics]==2;
    AdaptiveDetail=!Fast && !Quality;
    BaseScale=Quality?0.f:Fast?90.f:112.5f;
    LastSize=FIntPoint::ZeroValue;
    LastTick=0.;
    CurrentScale=0;
    Resolution={};
    SetDetail(Quality);
    SetGameValue(TEXT("r.VSync"),Options[Pref::Sync]);
    SetGameValue(TEXT("t.MaxFPS"),float(Pref::Caps[Options[Pref::Limit]]));
    SetGameValue(TEXT("r.Streaming.PoolSize"),Quality?960:512);
    SetGameValue(TEXT("r.Streaming.LimitPoolSizeToVRAM"),1);
    SetGameValue(TEXT("r.VolumetricFog"),0);
    SetGameValue(TEXT("r.MaxAnisotropy"),Quality?8:4);
    SetGameValue(TEXT("r.LightMaxDrawDistanceScale"),Quality?1.f:Fast?.48f:.68f);
    SetGameValue(TEXT("r.ViewDistanceScale"),Quality?1.f:.67f);
    SetGameValue(TEXT("r.Tonemapper.Sharpen"),.78f);
    SetGameValue(TEXT("r.TemporalAA.CurrentFrameWeight"),.08f);
    SetGameValue(TEXT("r.AntiAliasingMethod"),2);
    SetGameValue(TEXT("r.TemporalAA.Quality"),Quality?2:1);
    SetGameValue(TEXT("r.TemporalAA.Upsampling"),1);
    SetGameValue(TEXT("r.Shadow.RadiusThreshold"),.045f);
    SetGameValue(TEXT("r.ShadowQuality"),Quality?4:Fast?0:1);
    SetGameValue(TEXT("r.Shadow.MaxCSMResolution"),Quality?2048:512);
    SetGameValue(TEXT("r.Shadow.CSM.MaxCascades"),Quality?2:1);
    SetGameValue(TEXT("r.Shadow.MaxResolution"),Quality?512:128);
    SetGameValue(TEXT("r.Shadow.DistanceScale"),Quality?.54f:.29f);
    SetGameValue(TEXT("r.BloomQuality"),2);
    SetGameValue(TEXT("r.SSR.Quality"),Quality?3:1);
    SetGameValue(TEXT("r.SSR.HalfResSceneColor"),Quality?0:1);
    SetGameValue(TEXT("r.AmbientOcclusionLevels"),Quality?2:0);
    SetGameValue(TEXT("r.DepthOfFieldQuality"),0);
    SetGameValue(TEXT("r.LensFlareQuality"),0);
    SetGameValue(TEXT("r.SkyLight.RealTimeReflectionCapture"),1);
    SetGameValue(TEXT("r.SkyLight.RealTimeReflectionCapture.TimeSlice"),1);
    SetGameValue(TEXT("r.SceneColorFormat"),Quality?4:2);
    SetGameValue(TEXT("r.TranslucencyLightingVolume"),0);
    SetGameValue(TEXT("r.Velocity.EnableVertexDeformation"),0);
    SetGameValue(TEXT("r.Tonemapper.Quality"),Quality?4:2);
    if(Quality) SetGameValue(TEXT("r.ScreenPercentage"),100.f);
}
