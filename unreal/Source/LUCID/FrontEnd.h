#pragma once

#include "CoreMinimal.h"
#include "CityBook.h"

enum class ECityPage : uint8 { Off, Main, Guide, Controls, Options, Credits, Quit, Restart, ReturnParcel, Pass };

// The title view runs the same level as the game. A pause menu keeps the
// camera and all gameplay clocks still, including during a kick or a ride.
struct FCityFront
{
    static const TCHAR* ActivityName(int Index)
    {
        static const TCHAR* Names[]={TEXT("CHROMA"),TEXT("Local deliveries"),TEXT("Bus & taxi"),
            TEXT("Willow Five"),TEXT("Street circuits"),TEXT("Signal Lost"),TEXT("Night Edition")};
        static_assert(UE_ARRAY_COUNT(Names)==CityBook::Count);
        return Index>=0 && Index<CityBook::Count?Names[Index]:TEXT("City pass");
    }
    ECityPage Page=ECityPage::Off,PassFrom=ECityPage::Main;
    CityBook::Options Preferences,StoredOptions;
    CityBook::Log Book,StoredBook;
    CityBook::FieldNotes StoredNotes;
    bool Enabled=false,Title=false,WasFocused=false;
    bool OptionsReadable=true,BookReadable=true,NotesReadable=true;
    bool OptionsFailed=false,BookFailed=false,NotesFailed=false;
    bool LaunchRace=false;
    int Main=0,Activity=0,Setting=0,Topic=0,Answer=0,Line=0,Track=0;
    int LastAward=-1;
    int Paints() const {return Book.Paints();}
    float AwardTime=0.f,Age=0.f,Fade=0.f,SinceSave=0.f,SinceFail=0.f,MessageTime=0.f;
    FString Message,Postcard;
    FVector Eye=FVector::ZeroVector;
    FRotator Lens=FRotator::ZeroRotator;
    float Fov=76.f;
    bool HasView=false;
    bool Open() const {return Page!=ECityPage::Off;}
    bool Problem() const {return OptionsFailed || BookFailed || NotesFailed;}
    bool Steady() const {return Preferences[CityBook::Options::Steady]!=0;}
    void Tell(const FString& LineText,float Seconds=3.f){Message=LineText;MessageTime=Seconds;}
};
