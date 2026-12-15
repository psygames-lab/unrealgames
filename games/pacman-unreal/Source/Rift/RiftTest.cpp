#include "RiftMode.h"
#include "PsySession.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformMisc.h"

void ARiftPilot::TestGuest()
{
    bMuted=true;
    auto TickOnce=[&](){
        Run.Step([this](const TCHAR* Tag,int Code,int Detail) { OnEvent(Tag,Code,Detail); });
    };
    Key(EKeys::Enter);
    Key(EKeys::A);
    for (int I=0;I<6;++I) TickOnce();
    Release(EKeys::A);
    const auto Mid=Run.Pilot.XY();
    for (int I=0;I<10;++I) TickOnce();
    bool Controls=Mid.X>7 && Mid.X<8 && Mid==Run.Pilot.XY();
    Key(EKeys::Left);
    Key(EKeys::Down);
    for (int I=0;I<7;++I) TickOnce();
    Controls &= Run.Pilot.Dir==Circuit::South;
    Release(EKeys::Down);
    Controls &= Run.Request==Circuit::West;
    FlushPressedKeys();
    Controls &= Run.Request==0;
    Key(EKeys::F2);
    Key(EKeys::Enter);
    Key(EKeys::Left);
    for (int I=0;I<15;++I) TickOnce();
    Key(EKeys::Down);
    TickOnce();
    Controls &= Run.Pilot.Dir==Circuit::South;
    Key(EKeys::SpaceBar);
    Key(EKeys::SpaceBar);
    Controls &= Run.Request==0;
    Key(EKeys::F2);
    Key(EKeys::Enter);
    const char* Route="LLLLUULLDDLDDRRRRUURRDDRRRRRRUURUURUULLLDLLLDLDDUULULLULLUULLUURRRRDDRRUURRDDRRUURRRRDDLLDDLLUDDRDRLDURRDDRDDUULLDDLLUULLLUURUULLRUULLLDDLDULLLDD";
    for (const char* D=Route; *D && Screen!=EScreen::Won; ++D)
    {
        Key(*D=='U'?EKeys::Up:*D=='L'?EKeys::Left:*D=='R'?EKeys::Right:EKeys::Down);
        for (int I=0; I<12; ++I) TickOnce();
    }
    const bool Won=Screen==EScreen::Won && Run.Lives==3 && Run.Score>1200 && !Log->IsRecording();
    UE_LOG(LogTemp,Display,TEXT("RIFT guest remaining=%d lives=%d score=%d"),Run.Remaining,Run.Lives,Run.Score);
    Key(EKeys::Enter);
    for (int Round=0; Round<3; ++Round)
    {
        Key(EKeys::Right);
        for (int I=0;I<1800 && Screen==EScreen::Running;++I) TickOnce();
    }
    const bool Lost=Screen==EScreen::Lost && Run.Lives==0 && !Log->IsRecording();
    Key(EKeys::Enter);
    const bool Retry=Screen==EScreen::Ready && Run.Score==0 && Run.Lives==3 && Run.Remaining==104;
    Key(EKeys::F2);
    bMuted=false;
    if (Controls && Won && Lost && Retry && !Log->IsRecording())
    {
        UE_LOG(LogTemp,Display,TEXT("RIFT guest PASS"));
    }
    else
    {
        UE_LOG(LogTemp,Error,TEXT("RIFT guest FAIL controls=%d win=%d loss=%d retry=%d"),Controls,Won,Lost,Retry);
    }
}

// Only active with -RiftTest. Exercise the same commands as keyboard play.
void ARiftPilot::Demo(float Dt)
{
    DemoTime+=Dt;
    if (DemoTime<(DemoStage>=4 && DemoStage<=9 ? .53f : 1.35f) || FScreenshotRequest::IsScreenshotRequested()) return;
    auto Shot=[](const FString& Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir() / (Name+TEXT(".png"))),false,false);
    };
    if (DemoStage==1 && DemoTime<5) return;
    switch (DemoStage++)
    {
    case 1:
        Shot(TEXT("Port"));
        break;
    case 2:
        Key(EKeys::F1);
        Key(EKeys::Q); Key(EKeys::A); Key(EKeys::One);
        Key(EKeys::Tab); Key(EKeys::Enter);
        Key(EKeys::Enter);
        break;
    case 3:
        Shot(TEXT("Ready"));
        Key(EKeys::Right);
        break;
    case 4:
        Key(EKeys::V);
        Key(EKeys::Up);
        Key(EKeys::SpaceBar);
        break;
    case 5:
        Key(EKeys::SpaceBar);
        Key(EKeys::Left);
        break;
    case 6:
        Shot(TEXT("Circuit"));
        break;
    case 7:
        Key(EKeys::F2);
        Key(EKeys::F1); Key(EKeys::Tab); Key(EKeys::Tab); Key(EKeys::Enter);
        Key(EKeys::Enter);
        Key(EKeys::V);
        Key(EKeys::Left);
        break;
    case 8:
        Release(EKeys::Left);
        Key(EKeys::Right);
        break;
    case 9:
        Shot(TEXT("Chase"));
        Key(EKeys::Right);
        break;
    case 10:
        Key(EKeys::C);
        break;
    case 11:
        Shot(TEXT("Low"));
        break;
    case 12:
        Key(EKeys::F2);
        Key(EKeys::F1);
        if (FParse::Param(FCommandLine::Get(),TEXT("RiftObsTest"))) Key(EKeys::F3);
        else { Key(EKeys::Tab); Key(EKeys::Tab); }
        Key(EKeys::Enter);
        Key(EKeys::Enter);
        break;
    case 13:
        Key(EKeys::Left);
        break;
    case 14:
        Release(EKeys::Left);
        Key(EKeys::Right);
        Key(EKeys::SpaceBar);
        break;
    case 15:
        Key(EKeys::SpaceBar);
        Key(EKeys::Right);
        Release(EKeys::Right);
        break;
    case 16:
        UE_LOG(LogTemp,Display,TEXT("RIFT test ended"));
        Key(EKeys::Q);
        break;
    }
    DemoTime=0;
}
