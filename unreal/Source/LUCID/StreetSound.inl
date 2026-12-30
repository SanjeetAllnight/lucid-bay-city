// Continuous filtered noise rather than retriggering short ambience samples.
// Each source keeps its filter memory and phase across audio buffers.
struct FStreetSound
{
    static constexpr int Rate=24000;
    struct Voice
    {
        UAudioComponent* Source=nullptr;
        USoundWaveProcedural* Wave=nullptr;
        FRandomStream Rand;
        double Phase=0,Low=0,Mid=0,Drop=0,Gain=0;
        void Start(AActor* Host,int Id)
        {
            Rand.Initialize(890+Id);
            Source=NewObject<UAudioComponent>(Host);
            Source->bAutoActivate=false;
            Source->bAllowSpatialization=Id>=2;
            if(Id>=2)
            {
                FSoundAttenuationSettings Settings;
                Settings.bSpatialize=true;
                Settings.AttenuationShapeExtents=FVector(1200,0,0);
                Settings.FalloffDistance=13500;
                Source->AdjustAttenuation(Settings);
            }
            Source->RegisterComponent();
            Wave=NewObject<USoundWaveProcedural>(Host);
            Wave->SetSampleRate(Rate);
            Wave->NumChannels=1;
            Wave->Duration=INDEFINITELY_LOOPING_DURATION;
            Source->SetSound(Wave);
        }
        void Feed(int Id,double Level,float Dt,float Roof)
        {
            Gain=FMath::FInterpTo(Gain,Level,double(Dt),3.);
            if(Gain<.001)
            {
                if(Source->IsPlaying()) Source->Stop();
                return;
            }
            Source->SetVolumeMultiplier(Gain);
            Source->SetLowPassFilterEnabled(true);
            Source->SetLowPassFilterFrequency(17500.f-15800.f*Roof);
            if(Wave->GetAvailableAudioByteCount()<Rate/2)
            {
                int16 Samples[4800];
                for(auto& S:Samples)
                {
                    Phase+=1./Rate;
                    double N=Rand.FRand()*2.-1.;
                    Low+=.019*(N-Low);
                    Mid+=.19*(N-Mid);
                    Drop=Rand.FRand()<.0011f?Rand.FRand():Drop*.991;
                    double A;
                    switch(Id)
                    {
                    case 0: A=(Low*2.+Mid*.21)*(.81+.15*sin(Phase*.72)+.1*sin(Phase*.19));break;
                    case 1: A=(N-Mid)*.26+Mid*.33+Drop*N*.7; break;
                    case 2: A=Low+(.15*sin(Phase*314.16)+.09*sin(Phase*631.1)+Mid*.28)*(.7+.28*sin(Phase*4));break;
                    case 3: A=(Mid*.52+Low)*(.6+.35*sin(Phase*2.1))+Drop*N*.22;break;
                    default: A=Mid*.26+Low*.5+.29*sin(Phase*(Id==4?698.:486.))*FMath::Pow(FMath::Max(0.,sin(Phase*(Id==4?1.8:.84))),12.);
                    }
                    S=int16(FMath::Clamp(A*18000.,-32000.,32000.));
                }
                Wave->QueueAudio(reinterpret_cast<uint8*>(Samples),sizeof(Samples));
            }
            if(!Source->IsPlaying()) Source->Play();
        }
    } Voices[6];
    UAudioComponent* Foot=nullptr;
    FRandomStream R{620};
    float Last=0,Stride=0,Cover=0,Remaining=0;
    void Tick(ASurveyWalker* W,float Dt,float Rain,float Activity,float Factory)
    {
        if(!W->GetWorld()->GetAudioDeviceRaw()) return;
        if(!Foot)
        {
            for(int I=0;I<6;I++) Voices[I].Start(W,I);
            Foot=NewObject<UAudioComponent>(W);
            Foot->bAutoActivate=false;
            Foot->bAllowSpatialization=false;
            Foot->RegisterComponent();
        }
        FVector P=W->GetActorLocation();
        bool Inside=W->Sheltered(P+FVector(0,0,143)) || W->Driven>=0 || W->Ride.Aboard();
        Cover=FMath::FInterpTo(Cover,Inside?1.f:0.f,Dt,4.f);
        double Open=1.-.57*Cover;
        Voices[0].Feed(0,(.075+.15*Activity)*Open,Dt,Cover);
        Voices[1].Feed(1,.29*Rain*Open,Dt,Cover);
        FVector Sites[]={Court::Depot(),FVector(Southbank::Centre,FMath::Clamp(P.Y,-28000.,28000.),-155),Court::Plaza(),Court::Arcade()};
        double Levels[]={.26*Factory,.33+.16*Rain,.09*Activity,.12*Activity};
        for(int J=0;J<4;J++)
        {
            auto& V=Voices[2+J];
            V.Source->SetWorldLocation(Sites[J]+FVector(0,0,240));
            V.Feed(J+2,FVector::Dist2D(P,Sites[J])<14500?Levels[J]*Open:0.,Dt,Cover);
        }
        if(Remaining>0 && (Remaining-=Dt)<=0) Foot->Stop();
        float D=W->Travel-Last;
        Last=W->Travel;
        if(W->Driven>=0 || W->Ride.Aboard() || W->bDroneMode || W->JumpZ>1 || D<0 || D>130) {Stride=0;return;}
        Stride+=D;
        if(Stride<83) return;
        Stride-=83;
        double Wet=FMath::Clamp(W->Surface.Spray()*(1-Cover)+FMath::Max(0.f,W->Depth(P))*.026,0.,1.);
        double Tone=R.FRandRange(510.f,785.f),LP=0,Spatter=0;
        int16 S[6000];
        for(int I=0;I<6000;I++)
        {
            double T=double(I)/Rate,N=R.FRand()*2.-1.;
            LP+=.15*(N-LP);
            Spatter=R.FRand()<.002f?1.:Spatter*.975;
            double Heel=(LP+.43*sin(T*Tone))*exp(-51*T);
            double Toe=(N*.17+LP*.66)*exp(-38*FMath::Abs(T-.061));
            double Splash=Wet*(Spatter+.29)*N*exp(-14*T);
            S[I]=int16((Heel+Toe+Splash)*9500*FMath::Min(1.,T*700));
        }
        auto* Wave=NewObject<USoundWaveProcedural>(W);
        Wave->SetSampleRate(Rate);Wave->NumChannels=1;Wave->Duration=.25f;
        Wave->QueueAudio(reinterpret_cast<uint8*>(S),sizeof(S));
        Foot->Stop();Foot->SetSound(Wave);Foot->Play();Remaining=.26f;
    }
};
