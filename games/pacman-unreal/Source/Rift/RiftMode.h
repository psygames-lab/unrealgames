#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Circuit.h"
#include "RiftMode.generated.h"

class UPsySession;
class ACameraActor;
class UPointLightComponent;
class UInstancedStaticMeshComponent;

UCLASS()
class ARiftMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARiftMode();
};

UCLASS()
class ARiftHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

enum class EScreen { Title, Study, Ready, Running, Paused, Lost, Won };
enum class ECapture { Local, Offline, Bridge, Video };

UCLASS()
class ARiftPilot : public APlayerController
{
    GENERATED_BODY()
public:
    ARiftPilot();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
    virtual void FlushPressedKeys() override;
    Circuit::FRun Run;
    EScreen Screen = EScreen::Title;
    FString Subject, Editing, Notice;
    ECapture Mode=ECapture::Local, EditMode=ECapture::Local;
    bool bWide=false, bLow=false, bMuted=false;
    float Clock=0, NoticeUntil=0, Kick=0;
    float CueUntil=0;
    int CueCode=0;
    UPsySession* Log = nullptr;

private:
    float Accumulator=0;
    bool bCaptureError=false;
    bool bOpening=false, bQuitPending=false;
    FString PendingStop;
    int32 DemoStage=0;
    float DemoTime=0;
    ACameraActor* View=nullptr;
    AActor* Harbor=nullptr;
    AActor* Ships[4]={};
    UPointLightComponent* Lights[4]={};
    UStaticMeshComponent* Gems[Circuit::TileCount]={};
    UMaterialInstanceDynamic* Edge=nullptr;
    UInstancedStaticMeshComponent* Rain=nullptr;
    UInstancedStaticMeshComponent* Wake=nullptr;
    FVector Trail[16]={};
    AActor* Express=nullptr;

    void ConstructHarbor();
    void Animate(float Dt);
    void Key(FKey K);
    void Release(FKey K);
    TArray<FKey> Held;
    void Start();
    void Ready();
    void Finish(const FString& Reason);
    void Stop(const FString& Reason);
    void OnEvent(const TCHAR* Tag,int Code,int Detail);
    void Record(const FString& Type,const FString& Tag,int Code=0,int Detail=-1);
    void NotifyRun(const FString& Message);
    void Tone(float Pitch,float EndPitch,float Length);
    void Demo(float Dt);
    void TestGuest();
};
