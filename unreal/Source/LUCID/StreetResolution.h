#pragma once
#include <algorithm>
#include <cmath>

// Percentages are per axis. StreetScale is still a 720p-equivalent pixel
// budget, so larger windows and non-16:9 monitors have predictable costs.
struct FStreetResolution
{
    enum class Quality { Reduced, Balanced, High };
    Quality Mode=Quality::Balanced;
    float Scale=0, Floor=0;
    double GpuMs=0;
    int Frames=0, Skip=0, Stable=0;
    double Wall=0, Gpu=0;
    int Samples=0, NearThirty=0;

    void Reset(int Width,int Height,float Budget)
    {
        const float Pixels=std::sqrt(1280.f*720.f/(float(Width)*Height));
        Floor=std::clamp(75.f*Pixels,33.f,70.f);
        Scale=std::clamp(Budget*Pixels,Floor,100.f);
        Frames=Stable=Samples=NearThirty=0;
        Skip=16;
        Wall=Gpu=GpuMs=0;
        Mode=Quality::Balanced;
    }

    // Use actual wall time and completed GPU frames. The simulation clock
    // can be paused or fixed. CPU stalls must not force a GPU quality cut.
    void Sample(double ElapsedMs,double DeviceMs,bool Adaptive)
    {
        if(Skip>0){--Skip;return;}
        if(ElapsedMs<=0 || ElapsedMs>120) return;
        Wall+=std::min(ElapsedMs,75.);
        if(ElapsedMs>=31. && ElapsedMs<=35.5) ++NearThirty;
        if(DeviceMs>0 && DeviceMs<120){ Gpu+=std::min(DeviceMs,75.); ++Samples; }
        if(++Frames<20) return;
        const double Mean=Wall/Frames;
        // At a steady 30 Hz the wall clock includes the wait for present.
        // Never infer spare GPU time from that cadence alone.
        const bool Paced=NearThirty>=16 && Mean>=32. && Mean<=34.5;
        const bool Timed=Samples>=Frames/2;
        GpuMs=Timed?Gpu/Samples:Mean;
        Wall=Gpu=0;
        Frames=Samples=NearThirty=0;
        if(Paced && !Timed){Stable=0;return;}
        const double Cost=std::min(Mean,GpuMs);
        const double HeadroomMs=Paced?GpuMs:std::max(Mean,GpuMs);
        const bool Slow=Cost>31.5;
        const bool Fast=HeadroomMs<26.5;
        const auto Before=Mode;
        if(Adaptive)
        {
            // Release expensive shadows before sacrificing more pixels.
            // Require sustained spare time before restoring them.
            if(Mode==Quality::High)
            {
                if(Cost>29.) Mode=Quality::Balanced;
            }
            else if(Mode==Quality::Reduced)
            {
                Stable=(Scale>=72 && HeadroomMs<22.) ? Stable+1:0;
                if(Stable>=3) Mode=Quality::Balanced;
            }
            else if(Slow && (Scale<=63 || Cost>41.)) Mode=Quality::Reduced;
            else
            {
                Stable=(Scale>=95 && HeadroomMs<15.5) ? Stable+1:0;
                if(Stable>=4) Mode=Quality::High;
            }
        }
        if(Before!=Mode) Stable=0;
        const float OldScale=Scale;
        if(Slow && (Mode==Before || Cost>41.))
            Scale*=std::clamp(float(std::sqrt(29./Cost)),.83f,.96f);
        else if(Fast && Before==Mode)
            Scale*=HeadroomMs<20.?1.12f:1.05f;
        Scale=std::clamp(Scale,Floor,100.f);
        // Discard queued timings for the previous render size.
        if(Mode!=Before || Scale!=OldScale) Skip=4;
    }
};
