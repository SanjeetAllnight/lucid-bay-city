#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "SignalLost.h"
#include "RoadNetwork.h"
#include "Architecture.h"
#include "StreetResolution.h"
#include "Chroma.h"
#include "PlayerMovement.h"
#include "StreetWater.h"
#include "Transit.h"
#include "ShopRounds.h"
#include "PrintArcade.h"
#include "WillowMatch.h"
#include "FrontEnd.h"
#include "Survey.generated.h"

enum class EInteractId : uint8
{
    None = 0,
    GaugeEast,
    GaugeWest,
    GaugeHarbor,
    SpareFuse,
    WestRelay,
    HarborTerminal
};

enum class EModalState : uint8
{
    None = 0,
    Guide,
    Relay,
    HarborLog,
    Dispatch,
    Compare
};

enum class EMissionCue : uint8
{
    RadioBeep = 0,
    Pickup,
    GaugeLog,
    RelaySwitch,
    RelayError,
    RelayOnline,
    DispatchSent,
    DoorLatch,
    DoorClose,
    ShopBell,
    Workshop,
    Kick,
    Bounce,
    Post,
    Net,
    SwitchClick,
    Shutter,
    StampPress
};

struct FInteractable
{
    EInteractId Id = EInteractId::None;
    FVector Location = FVector::ZeroVector;
    float Range = 450.f;
    float MinDot = -1.f;
    bool bHold = false;
    bool bActive = false;
};

UCLASS()
class ASurveyMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASurveyMode();
};

UCLASS()
class ASurveyWalker : public APawn
{
    GENERATED_BODY()
public:
    ASurveyWalker();
    void BeginPlay() override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
    void Tick(float Dt) override;
    void CalcCamera(float Dt, FMinimalViewInfo& Out) override;
    int32 Target() const;
    float Depth(FVector P, int Layout=-1) const;
    double ActiveGround(FVector P) const;
    bool IsBlockingModal() const { return Modal==EModalState::Relay || Modal==EModalState::HarborLog || Modal==EModalState::Dispatch; }
    bool IsGuideOpen() const { return Modal==EModalState::Guide; }
    SignalLost::Mission Mission;
    EModalState Modal=EModalState::None;
    SignalLost::DispatchPriority SelectedPriority=SignalLost::DispatchPriority::DistrictPatrol;
    FString RelayFeedback;
    EInteractId FocusedTarget=EInteractId::None;
    FString StatusHint;
    float StatusHintTimer=0;
    SignalLost::RadioId ActiveRadio=SignalLost::RadioId::None;
    float RadioTimer=0;
    float RadioDuration=0;
    float StormFrame=24.f;
    int LayoutMode=0; // 0 = raised Canal Ave, 1 = level Canal Ave
    bool bDroneMode=false;
    bool bScanning=false;
    bool bScanHit=false;
    FString ScanStatus;
    float ScanRaisedMm=0, ScanLevelMm=0, ScanDistM=0;
    bool bFlashlightOn=false;
    float DepthAt(FVector P, float AtFrame, int Layout=0) const;
    bool Playback=false;
    int WeatherMode=0;
    float Progress=0;
    bool FreeRoam=true, CityMap=false;
    int RouteChoice=0, PinnedStop=-1, RouteKind=0, PinnedKind=0;
    bool ReturnStop=false,PinnedReturn=false;
    int MapStop() const {return RouteChoice+(ReturnStop && RouteKind<2?Roads::HubCount:0);}
    Roads::Directions StopRoute;
    void ChooseRoute(int Index);
    bool HideUI=false, Profile=false;
private:
    friend class FCityMotion;
    friend class FCityLife;
    friend struct FStreetSound;
    TSharedPtr<class FCityLife> Life;
    friend class FPedestrians;
    friend struct FWillowMatch;
    FWillowMatch WillowGame;
    FCityFront Front;
    void PrepareFront();
    void SetPointer(APlayerController* PC);
    bool HandleFront(float Dt,APlayerController* PC);
    void OpenFront(ECityPage Page);
    void LeaveFront(bool ResumeSpot=true);
    void MainAction(int Index);
    bool CanStartActivity() const;
    void StartActivity();
    void VisitDistrict(int Area);
    void ApplyGraphics();
    void ApplyScreen();
    void ApplyAudio();
    void ReadLook(APlayerController* PC,float& X,float& Y);
    void SaveProgress(float Dt,bool Force=false);
    void Stamp(CityBook::Page Page,bool Notify=true);
    bool FrontCamera(FMinimalViewInfo& Out) const;
    void SavePass();
    void CheckPass();
    friend class ASurveyHUD;
    TSharedPtr<class FCityMotion> Motion;
    Street::Ride Ride;
    FShopRounds Shops;
    void SetUpShops();
    int ShopNear() const;
    bool MeetShop(int Id);
    bool ShopOpen(int Id) const;
    bool CanWaitForShop(int Id) const;
    void WaitForShop(int Id);
    void UpdateHours();
    void TalkShop(int Id);
    void ShopConfirm();
    void CounterView(FMinimalViewInfo& Out);
    FVector ShopDirection(FVector Here,int Id) const;
    TArray<FVector,TInlineAllocator<4>> PlatformSteps;
    int NearbyService(int& Kind) const;
    bool FindPlatform(int Id,int Kind,FVector& P,bool AvoidPeople=true) const;
    bool VisitPlatform(int Id,int Kind);
    void JoinService(int Id,int Kind);
    void TickRide(float Dt,APlayerController* PC);
    void ServiceCamera(float Dt,FMinimalViewInfo& Out);
    bool StopEarly(Street::Car& Bus);
    bool LeaveService(const Street::Car& Bus);
    // Parked cars keep their identity as the player changes seats or walks away.
    int Driven=-1, NearbyCar=-1;
    bool SandboxActive=false, ThirdPerson=true, LookBack=false;
    // Last completed camera relative to the player, also valid on fast travel.
    FVector ViewOffset=FVector(0,0,174);
    double ViewPixels=1200., FollowLength=321.;
    double FootYaw=0, CarYaw=0, Speed=0, Steering=0, Orbit=0, ChasePitch=-13;
    float Boost=1, LookTimer=0;
    bool Boosting=false;
    int PassChain=0;
    float ChainWindow=0;
    TArray<double> PassDistance;
    void CleanPasses(float Dt);
    void UpdateAvatar(float Dt,FVector Delta=FVector::ZeroVector);
    void ChaseCamera(float Dt,FMinimalViewInfo& Out);
    FPhotoWalk Photo;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Prints[4];
    void SetPhotoMode(bool Enable);
    bool VisitShop(int Face);
    int FrameShop() const;
    bool PhotoSightline(FVector Eye,FVector Sign) const;
    void TakePhoto();
    void FinishPhoto();
    void LoadPrints();
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> GalleryPanels;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInterface> PaperMaster;
    bool InGalleryRange=false;
    int Mounted=0;
    void InstallGallery();
    void RefreshGallery();
    bool VisitGallery();
    int ClosestPrint() const;
    bool Showing() const;
    bool Garage=false, MenuPointer=false;
    int GarageModel=3, FinishIndex=0;
    TArray<int> GarageFleet;
    void OpenGarage();
    void CallVehicle();
    void ReleaseParkingLights(int Index);
    FPlantedTurn PivotTurn;
    FSeatMotion Seat;
    class UStaticMeshComponent* CabinParts[3]{};
    bool BeginSeat(int Index,bool Entering);
    void SeatTick(float Dt,bool Reverse);
    void SeatCamera(FMinimalViewInfo& Out);
    void RestoreBody();
    void StartDriving(int Index);
    void ChangeSeat();
    void Park();
    void Drive(float Dt,int Gas,int Turn,bool Handbrake,bool Rush);
    bool DriveClear(FVector P,FVector Forward,int Sign) const;
    FString VehicleName(int Index) const;
    static const TCHAR* ModelName(int Model);
    static FLinearColor GarageColor(int Index);
    void ToggleSprint();
    void CheckGate(float Dt);
    FVector GatePoint(int Offset=0) const;
    int Circuit=-1, Gate=0;
    float RaceTime=0,BestLap=0;
    FString RaceName;
    TArray<FVector> Gates;
    double CameraDistance=0;
    TSharedPtr<class FPedestrians> Pedestrians;
    bool TrafficCapture=false, ArchitectureCapture=false;
    void CaptureStreet(float Dt, APlayerController* PC);
    void WriteFrame(int32 Width,int32 Height,const TArray<FColor>& Pixels);
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Drops;
    UPROPERTY() TObjectPtr<class UTexture2D> CoverTex;
    TSharedPtr<struct FRainBatch> Ribbons;
    FStreetWater Surface;
    void RefreshCover(FVector Eye);
    void DrawWeather(const FMinimalViewInfo& View);
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> WetRoad;
    UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> Mist;
    UPROPERTY() TObjectPtr<class USpotLightComponent> Flashlight;
    UPROPERTY() TObjectPtr<class UAudioComponent> CueAudio;
    float CueTimer=0;
    void UpdateFlashlight();
    void UpdateMissionAmbient(float Dt);
    void PlayCue(EMissionCue Cue);
    TArray<FBox> Shelters, NearbyShelters;
    FVector ShelterOrigin=FVector(1.e6,1.e6,0);
    TMap<FIntPoint,TArray<int32>> ShelterCells;
    bool Sheltered(FVector P) const;
    Architecture::DetailPool StreetDetail;
    void ReadShelters();
    double StormTime=0;
    float Rain=.78f, WeatherTimer=0;
    void Weather(float Dt);
    TArray<FBox> Blocks, CourtObstacles;
    TMap<FIntPoint,TArray<FBox>> StreetCells;
    void AddStreetBox(const FBox& B);
    bool StreetBlocked(FVector P,double Bottom,double Top) const;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> StreetLamps;
    TArray<FInteractable> Interactables;
    EInteractId ActiveHoldId=EInteractId::None;
    bool bRequireERelease=false;
    TArray<float> Fields;
    FVector VelocityXY=FVector::ZeroVector;
    struct FParkedCar
    {
        TWeakObjectPtr<class UStaticMeshComponent> Comp;
        FVector BaseLoc=FVector::ZeroVector;
        FRotator BaseRot=FRotator::ZeroRotator;
        double BaseGround=0, BasePitch=0, BaseRoll=0;
    };
    TArray<FParkedCar> ParkedCars;
    TArray<TWeakObjectPtr<class UStaticMeshComponent>> RoadMeshes;
    TArray<TWeakObjectPtr<class UStaticMeshComponent>> TrimMeshes;
    TArray<TWeakObjectPtr<class UStaticMeshComponent>> PropMeshes;
    float CurrentFOV=92.f;
    float DroneVertVel=0;
    void ToggleLayout();
    void SeekStorm(float DeltaFrames);
    void UpdateScanner();
    bool FlightBlocked(const FVector& P) const;
    bool CanLandAt(const FVector& P) const;
    void SetDroneVisibility(bool Airborne);
    void ToggleDrone();
    bool FleetCapture=false, PropCapture=false, MissionCapture=false, PhaseDCapture=false, ReflectCapture=false, AdaptiveDetail=false, HighDetail=false;
    float ReflectStrength=-1.f;
    void WriteReflectFrame(int32 Width, int32 Height, const TArray<FColor>& Pixels);
    int CaptureWarmup=0;
    void SetDetail(bool Enabled);
    int MouseWarmup=10;
    float Travel=0, JumpZ=0, JumpSpeed=0;
    bool Blocked(FVector P) const;
    bool StaticBlocked(FVector P) const;
    void Step(FVector Delta);
    void ResetWalk();
    void ResetMission(bool KeepERelease=false);
    void InitInteractables();
    void BuildMissionProps();
    void SyncMissionVisuals();
    bool IsInteractableEligible(EInteractId Id) const;
    bool HasLineOfSight(const FVector& Start, const FVector& End) const;
    EInteractId FindBestInteractable() const;
    void SetStatusHint(const FString& Text, float Duration=3.f);
    void ClearRadioDisplay();
    void UpdateRadio(float Dt);
    void ActivateInteractable(EInteractId Id);
    void Sample(float Dt, bool Held, bool JustPressed=false);
    void Verify();
    UPROPERTY() TObjectPtr<class AActor> PropRoot;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> SpareFuseMesh;
    UPROPERTY() TObjectPtr<class UPointLightComponent> FuseGlow;
    UPROPERTY() TObjectPtr<class UPointLightComponent> RelayGlow;
    UPROPERTY() TObjectPtr<class UPointLightComponent> HarborGlow;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> RelayLampMat;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> HarborLampMat;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> GaugeDotMats[3];
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> RelayLedMats[4];
    UPROPERTY() TObjectPtr<class UTextRenderComponent> FuseLabel;
    UPROPERTY() TObjectPtr<class UTextRenderComponent> RelayLabel;
    UPROPERTY() TObjectPtr<class UTextRenderComponent> HarborLabel;
    void RunRoute(float Dt);
    void RunCityBaseline(APlayerController* PC,float Dt,FIntPoint Size);
    int32 Frame=0;
    FIntPoint LastSize=FIntPoint::ZeroValue;
    void UpdateScale(FIntPoint Size);
    float BaseScale=0, CurrentScale=0;
    FStreetResolution Resolution;
    double LastTick=0;
    TArray<double> Timings;
    double Previous=0;
};

enum class EMenuPick : uint8 { None, Close, Number, District, Service, Accept, Clear, Model, Paint, Replay,
    PhotoWalk, OtherStop, VisitStop, Directory, Counter, Gallery, Football, Main, Activity, Setting,
    Previous, Next, Topic, Answer, Passport, Defaults, Export, WaitShop };
struct FMenuTarget
{
    FBox2D Bounds{ForceInit};
    EMenuPick Action=EMenuPick::None;
    int Index=-1;
};

UCLASS()
class ASurveyHUD : public AHUD
{
    GENERATED_BODY()
public:
    void DrawHUD() override;
    FMenuTarget Pick(float X,float Y) const;
private:
    TArray<FMenuTarget> Targets;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> CornerMask;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Curtain;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> CoverPhoto;
    int CoverIndex=-1;
    int LastMode=-1;
    float ModeSince=0.f;
};
