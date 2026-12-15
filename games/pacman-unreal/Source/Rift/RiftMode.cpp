#include "RiftMode.h"
#include "PsySession.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"
#include "UnrealClient.h"

using namespace Circuit;

ARiftMode::ARiftMode()
{
    DefaultPawnClass = nullptr;
    PlayerControllerClass = ARiftPilot::StaticClass();
    HUDClass = ARiftHUD::StaticClass();
}

ARiftPilot::ARiftPilot()
{
    bAutoManageActiveCameraTarget = false;
    PrimaryActorTick.bCanEverTick = true;
}

void ARiftPilot::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    Log = GetGameInstance()->GetSubsystem<UPsySession>();
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    SetShowMouseCursor(true);
    ConstructHarbor();
    Animate(0);
    if (FParse::Param(FCommandLine::Get(),TEXT("RiftTest")))
    {
        TestGuest();
        DemoStage=1;
    }
}

void ARiftPilot::EndPlay(const EEndPlayReason::Type Reason)
{
    if (IsValid(Log) && Log->IsRecording()) Finish(TEXT("shutdown"));
    Super::EndPlay(Reason);
}

void ARiftPilot::Tone(float Pitch,float EndPitch,float Length)
{
    if (bMuted || !GetWorld()->AllowAudioPlayback()) return;
    auto* Wave=NewObject<USoundWaveProcedural>();
    constexpr int Rate=24000;
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=Length;
    Wave->bLooping=false;
    TArray<int16> Samples;
    for (int I=0; I<Length*Rate; ++I)
    {
        float T=float(I)/Rate, U=T/Length;
        float Phase=2*PI*T*FMath::Lerp(Pitch,EndPitch,U*.5f);
        Samples.Add(int16(5200*FMath::Min(1.f,T*200)*(1-U)*(1-U)*(FMath::Sin(Phase)+.22f*FMath::Sin(Phase*2))));
    }
    Wave->QueueAudio(reinterpret_cast<uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    if (auto* Audio=UGameplayStatics::SpawnSound2D(this,Wave))
        Audio->FadeOut(Length,0);
}

void ARiftPilot::NotifyRun(const FString& Message)
{
    Notice=Message;
    NoticeUntil=Clock+4;
}

void ARiftPilot::Record(const FString& Type,const FString& Tag,int Code,int Detail)
{
    if (!Log->IsRecording() || bCaptureError || !PendingStop.IsEmpty() || bOpening) return;
    const FVector2D P=Run.Pilot.XY();
    const FString Data=FString::Printf(TEXT("{\"tick\":%d,\"x\":%.4f,\"y\":%.4f,\"score\":%d,\"lives\":%d,\"remaining\":%d,\"nova_ticks\":%d,\"detail\":%d,\"camera\":\"%s\"}"),
        Run.Tick,P.X,P.Y,Run.Score,Run.Lives,Run.Remaining,Run.Boost,Detail,bWide ? TEXT("map") : bLow ? TEXT("low") : TEXT("chase"));
    bCaptureError=!Log->LogEvent(Type,Tag,Data,Code,Tag);
    if (bCaptureError)
    {
        Log->EndSession(TEXT("interrupted"));
        NotifyRun(TEXT("CAPTURE FAILED  /  CHECK DISK"));
    }
}

void ARiftPilot::Start()
{
    Held.Reset();
    Run=FRun();
    Accumulator=0;
    Kick=0;
    NoticeUntil=0;
    bCaptureError=false;
    if (!Subject.IsEmpty())
    {
        if (!Log->StartSession(TEXT("pacman-unreal"),TEXT("rift"),Subject,TEXT("1.2.0"),TEXT("rift.harbor"),TEXT("1.0.0"),Mode==ECapture::Offline))
        {
            NotifyRun(TEXT("COULD NOT START LOG"));
            return;
        }
        if (Mode==ECapture::Bridge || Mode==ECapture::Video)
        {
            Screen=EScreen::Title;
            const FString Relative=FPlatformProperties::RequiresCookedData() ?
                TEXT("../PsyBridge/PsyBridge.exe") : TEXT("../../../psybridge/dist/PsyBridge/PsyBridge.exe");
            bOpening=Log->OpenBridgeMock(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/Relative),Mode==ECapture::Video);
            if (!bOpening)
            {
                const bool MissingWindow=Log->GetBridgeError()==TEXT("window_missing");
                Finish(TEXT("open_failed"));
                NotifyRun(MissingWindow ? TEXT("OBS REQUIRES A STANDALONE WINDOW") : TEXT("PSYBRIDGE UNAVAILABLE  /  CHECK INSTALL"));
            }
            return;
        }
    }
    Ready();
}

void ARiftPilot::Ready()
{
    bOpening=false;
    NoticeUntil=0;
    if (Log->IsRecording() && !Log->BeginBlock())
    {
        Finish(TEXT("open_failed"));
        return;
    }
    if (Mode==ECapture::Offline) Record(TEXT("media"),TEXT("start_anchor"),241);
    if (Mode==ECapture::Video) { CueCode=241; CueUntil=Clock+.35f; }
    Screen=EScreen::Ready;
    Tone(300,950,.34f);
}

void ARiftPilot::Stop(const FString& Reason)
{
    if (!Log->IsRecording() || !PendingStop.IsEmpty()) return;
    if (Mode==ECapture::Offline) Record(TEXT("media"),TEXT("end_anchor"),242);
    if (Log->GetBridgeState()==EPsyBridgeState::Ready && Log->CloseBridge())
    {
        if (Mode==ECapture::Video)
        {
            CueCode=242;
            CueUntil=Clock+.35f;
            Tone(950,300,.34f);
        }
        PendingStop=Reason;
        return;
    }
    Finish(Reason);
}

void ARiftPilot::Finish(const FString& Reason)
{
    const bool Saved=Log->EndSession(Reason);
    bOpening=false;
    PendingStop.Reset();
    CueUntil=0;
    NotifyRun(!Saved ? TEXT("INCOMPLETE RECORDING") : Mode==ECapture::Video ?
        TEXT("VIDEO + LOG SAVED  /  Saved/PsyUnreal") : TEXT("SAVED  /  Saved/PsyUnreal"));
    UE_LOG(LogTemp,Display,TEXT("RIFT recording %s %s"),Saved ? TEXT("closed"):TEXT("incomplete"),*Log->GetSessionDirectory());
}

void ARiftPilot::OnEvent(const TCHAR* Tag,int Code,int Detail)
{
    Record(TEXT("gameplay"),Tag,Code,Detail);
    if (Code==0 && Detail>=0) Tone(680+Run.Remaining%4*55,990,.075f);
    if (Code==20 || Code==21) { Kick=.36f; Tone(420,1560,.52f); }
    if (Code==22) { Kick=.52f; Tone(310,45,.6f); }
    if (Code==42 || Code==41)
    {
        Screen=Code==42 ? EScreen::Won : EScreen::Lost;
        Stop(Tag);
        Tone(350,Code==42 ? 1780 : 60,.9f);
    }
    else if (Code==22) { Held.Reset(); Screen=EScreen::Ready; }
}

static int SteerDirection(FKey K)
{
    if (K==EKeys::Left || K==EKeys::A) return West;
    if (K==EKeys::Right || K==EKeys::D) return East;
    if (K==EKeys::Up || K==EKeys::W) return North;
    if (K==EKeys::Down || K==EKeys::S) return South;
    return 0;
}

void ARiftPilot::Release(FKey K)
{
    if (!Held.Remove(K) || Screen!=EScreen::Running) return;
    int D=Held.IsEmpty() ? 0 : SteerDirection(Held.Last());
    Run.Steer(D,Held.Num()>1 ? SteerDirection(Held[Held.Num()-2]) : 0);
    Record(TEXT("input"),TEXT("release"),0,D);
}

void ARiftPilot::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    Held.Reset();
    Run.Steer(0);
}

bool ARiftPilot::InputKey(const FInputKeyEventArgs& Args)
{
    if (Log && Args.Event==IE_Pressed) Key(Args.Key);
    if (Log && Args.Event==IE_Released) Release(Args.Key);
    if (Args.Key==EKeys::F1 || Args.Key==EKeys::F2 || Args.Key==EKeys::Escape) return true;
    return Super::InputKey(Args);
}

void ARiftPilot::Key(FKey K)
{
    if (Screen==EScreen::Title && K==EKeys::LeftMouseButton)
    {
        int Width,Height;
        float X,Y;
        GetViewportSize(Width,Height);
        const float Scale=FMath::Min(Width/1600.f,Height/900.f);
        if (!GetMousePosition(X,Y) || Scale<=0) return;
        X=(X-Width*.5f)/Scale+800;
        Y=(Y-Height*.5f)/Scale+450;
        if (Y>=662 && Y<=728 && X>=452 && X<=647) K=EKeys::Q;
        else if (Y>=748 && Y<=815 && X>=82 && X<=285) K=EKeys::F1;
        else if (Y<662 || Y>728 || X<82 || X>422) return;
    }
    if (Screen==EScreen::Study)
    {
        if (K==EKeys::Escape) Screen=EScreen::Title;
        else if (K==EKeys::BackSpace) Editing.LeftChopInline(1);
        else if (K==EKeys::F3) EditMode=EditMode==ECapture::Video ? ECapture::Bridge : ECapture::Video;
        else if (K==EKeys::Tab)
            EditMode=EditMode==ECapture::Local ? ECapture::Offline : EditMode==ECapture::Offline ? ECapture::Bridge : ECapture::Local;
        else if (K==EKeys::Enter)
        {
            Subject=Editing;
            Mode=Subject.IsEmpty() ? ECapture::Local : EditMode;
            Screen=EScreen::Title;
            NotifyRun(Subject.IsEmpty() ? TEXT("GUEST  /  LOG OFF") : TEXT("STUDY READY"));
        }
        else if (Editing.Len()<18)
        {
            const FString S=K.ToString();
            const FString Digits[]={TEXT("Zero"),TEXT("One"),TEXT("Two"),TEXT("Three"),TEXT("Four"),TEXT("Five"),TEXT("Six"),TEXT("Seven"),TEXT("Eight"),TEXT("Nine")};
            if (S.Len()==1 && FChar::IsAlnum(S[0])) Editing+=S.ToUpper();
            for (int I=0;I<10;++I) if (S==Digits[I] || S==FString::Printf(TEXT("NumPad%d"),I)) Editing+=FString::FromInt(I);
            if (K==EKeys::Hyphen) Editing+=TEXT("-");
        }
        return;
    }
    if (K==EKeys::M) { bMuted=!bMuted; NotifyRun(bMuted ? TEXT("AUDIO OFF") : TEXT("AUDIO ON")); return; }
    if (K==EKeys::Q || (K==EKeys::Escape && Screen==EScreen::Title && !bOpening && PendingStop.IsEmpty()))
    {
        Stop(TEXT("operator_stop"));
        if (!PendingStop.IsEmpty()) bQuitPending=true;
        else UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        return;
    }
    if (!PendingStop.IsEmpty() || (bOpening && K!=EKeys::Escape && K!=EKeys::F2)) return;
    if (K==EKeys::F1 && Screen==EScreen::Title)
    {
        Editing=Subject;
        EditMode=Mode;
        Screen=EScreen::Study;
        return;
    }
    if (K==EKeys::Escape || K==EKeys::F2)
    {
        Stop(TEXT("operator_stop"));
        Held.Reset();
        Run=FRun();
        Screen=EScreen::Title;
        return;
    }
    if (Screen==EScreen::Title || Screen==EScreen::Won || Screen==EScreen::Lost)
    {
        if (K==EKeys::Enter || K==EKeys::SpaceBar || K==EKeys::LeftMouseButton) Start();
        return;
    }
    if (K==EKeys::V || K==EKeys::C)
    {
        if (K==EKeys::V) { bWide=!bWide; bLow=false; }
        else { bLow=!bLow; bWide=false; }
        Record(TEXT("gameplay"),TEXT("camera"));
        return;
    }
    if ((K==EKeys::SpaceBar || K==EKeys::P) && Screen!=EScreen::Ready)
    {
        bool Pausing=Screen==EScreen::Running;
        Held.Reset();
        Run.Steer(0);
        Screen=Pausing ? EScreen::Paused : EScreen::Running;
        OnEvent(Pausing ? TEXT("pause"):TEXT("resume"),Pausing ? 11:12,-1);
        return;
    }
    if (Screen==EScreen::Paused) return;
    int D=SteerDirection(K);
    if (!D) return;
    if (Screen==EScreen::Ready)
    {
        if (!Open(Circuit::Start+D)) return;
        Screen=EScreen::Running;
        OnEvent(TEXT("round_start"),10,-1);
    }
    Held.Remove(K);
    Held.Add(K);
    Record(TEXT("input"),TEXT("turn"),0,D);
    Run.Steer(D,Held.Num()>1 ? SteerDirection(Held[Held.Num()-2]) : 0);
}

void ARiftPilot::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!View) return;
    Clock+=Dt;
    const auto Link=Log->GetBridgeState();
    if (Link==EPsyBridgeState::Interrupted)
    {
        const FString Why=Log->GetBridgeError();
        Finish(TEXT("interrupted"));
        if (Why==TEXT("obs_busy")) NotifyRun(TEXT("OBS BUSY  /  CHECK ACTIVE OUTPUTS"));
        else if (Why==TEXT("obs_audio")) NotifyRun(TEXT("OBS  /  MUTE GLOBAL MIC AND DESKTOP"));
        else if (Why==TEXT("window_missing")) NotifyRun(TEXT("OBS  /  NEED ONE GAME WINDOW"));
        else if (Mode==ECapture::Video) NotifyRun(TEXT("VIDEO INCOMPLETE  /  CHECK OBS"));
        else NotifyRun(TEXT("BRIDGE LOST  /  INCOMPLETE RECORDING"));
        Screen=EScreen::Title;
        Run=FRun();
        Held.Reset();
    }
    else if (bOpening && Link==EPsyBridgeState::Ready) Ready();
    else if (Link==EPsyBridgeState::Closed) Finish(PendingStop);
    if (bQuitPending && PendingStop.IsEmpty())
    {
        UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        return;
    }
    if (bOpening || !PendingStop.IsEmpty())
    {
        NotifyRun(bOpening ? TEXT("CONNECTING TO PSYBRIDGE  /  ESC CANCEL") : TEXT("SAVING  /  WAITING FOR PSYBRIDGE"));
        Animate(Dt);
        return;
    }
    SetShowMouseCursor(Screen==EScreen::Title || Screen==EScreen::Study || Screen==EScreen::Won || Screen==EScreen::Lost);
    if (DemoStage) Demo(Dt);
    if (Screen==EScreen::Running)
    {
        Accumulator+=Dt;
        while (Accumulator>=1.f/Hz && Screen==EScreen::Running)
        {
            for (int I=15; I>0; --I) Trail[I]=Trail[I-1];
            const auto P=Run.Pilot.XY();
            Trail[0]=Run.Request ? FVector(6-P.Y,P.X-8,0)*200 + FVector(0,0,45) : FVector(0,0,-500);
            Run.Step([this](const TCHAR* Tag,int Code,int Detail){ OnEvent(Tag,Code,Detail); });
            Accumulator-=1.f/Hz;
            if (Run.Tick%6==0) Record(TEXT("state"),TEXT("pilot"));
        }
    }
    Kick=FMath::Max(0.f,Kick-Dt);
    Animate(Dt);
}
