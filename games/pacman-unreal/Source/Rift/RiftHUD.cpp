#include "RiftMode.h"
#include "PsySession.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Fonts/SlateFontInfo.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

void ARiftHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* P=Cast<ARiftPilot>(PlayerOwner);
    if (!P || !P->Log || !Canvas) return;
    const float S=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    const float X0=(Canvas->SizeX-1600*S)*.5f,Y0=(Canvas->SizeY-900*S)*.5f;
    using C=FLinearColor;
    const C Ice(.85f,.97f,1), Ink(.002f,.008f,.024f), Sky(.06f,.76f,1), Sun(1,.46f,.048f), Mint(.06f,1,.64f), Dim(.48f,.66f,.8f);
    auto Rect=[&](float X,float Y,float W,float H,C Tint){ DrawRect(Tint,X0+X*S,Y0+Y*S,W*S,H*S); };
    auto Line=[&](float X,float Y,float X2,float Y2,C Tint,float Width){ DrawLine(X0+X*S,Y0+Y*S,X0+X2*S,Y0+Y2*S,Tint,Width*S); };
    auto Text=[&](FString Str,float X,float Y,float Size,C Tint,bool Center=false,bool Italic=false)
    {
        FSlateFontInfo Font(GEngine->GetMediumFont(),Size*S,Italic ? FName("BlackItalic") : FName("Bold"));
        FCanvasTextItem Item(FVector2D(X0+X*S,Y0+Y*S),FText::FromString(Str),Font,Tint);
        Item.bCentreX=Center;
        Item.EnableShadow(C(0,0,0,.66f),FVector2D(1,2)*S);
        Canvas->DrawItem(Item);
    };
    auto Badge=[&](float X,float Y,C Color)
    {
        for (int J=0;J<3;J++) Line(X+J*11,Y+18,X+J*11+8,Y,Color,6);
    };
    EScreen State=P->Screen;
    const auto& Run=P->Run;
    if (State==EScreen::Title || State==EScreen::Study)
    {
        for(int I=0;I<160;++I)
            Rect(I*5,0,5,900,C(.002f,.006f,.021f,.98f*(1-I/160.f)));
        Badge(80,69,Sky);
        Text(TEXT("PSYGAMES   /   ARCADE"),132,64,15,Ice);
        Text(TEXT("01     /     PORT  MERIDIAN"),80,216,16,Sun);
        if (State==EScreen::Title)
        {
            Text(TEXT("RIFT"),66,223,109,Ice,false,true);
            Text(TEXT("RUN"),66,357,109,Sky,false,true);
            Text(TEXT("Sweep the sparks.   Evade the sentries."),82,546,18,Ice);
            Text(TEXT("Grab a green core to turn the chase around."),82,582,15,Dim);
            Rect(82,662,340,66,Sun);
            Text(TEXT("LAUNCH"),107,676,22,Ink,false,true);
            Text(TEXT("ENTER"),300,684,13,Ink);
            Line(382,695,400,695,Ink,3);
            Line(393,688,400,695,Ink,3);
            Line(393,702,400,695,Ink,3);
            Text(TEXT("F1    STUDY TOOLS"),84,767,14,Ice);
            Text(P->Subject.IsEmpty() ? TEXT("GUEST   /   LOG OFF") : P->Mode==ECapture::Video ? TEXT("OBS VIDEO + MOCK") : P->Mode==ECapture::Bridge ? TEXT("BRIDGE MOCK") : P->Mode==ECapture::Offline ? TEXT("OFFLINE MOCK") : TEXT("LOCAL LOG"),292,767,14,P->Subject.IsEmpty()?Dim:Mint);
            Text(P->bMuted ? TEXT("M    SOUND OFF") : TEXT("M    SOUND ON"),1375,823,14,Ice);
            Rect(452,662,195,66,C(.004f,.014f,.034f,.93f));
            Text(TEXT("Q    QUIT"),486,680,18,Ice);
        }
        else
        {
            Rect(64,250,645,497,C(.002f,.012f,.036f,.92f));
            Rect(64,250,5,497,Sky);
            Text(TEXT("STUDY TOOLS"),94,272,36,Ice,false,true);
            Text(TEXT("After consent, enter a participant code. No real names."),96,357,15,Ice);
            Text(TEXT("Leave blank for guest play without a recording."),96,392,15,Dim);
            Rect(96,453,562,68,C(.03f,.07f,.13f));
            Text(P->Editing+(FMath::Frac(P->Clock)<.5f?TEXT("_"):TEXT("")),112,464,24,Sky);
            const bool Video=P->EditMode==ECapture::Video;
            Text(Video ? TEXT("F3    OBS VIDEO + LIVE MOCK    /    ON") : P->EditMode==ECapture::Bridge ? TEXT("TAB    PSYBRIDGE  /  LIVE MOCK") : P->EditMode==ECapture::Offline ? TEXT("TAB    LOCAL LOG  +  OFFLINE MOCK") : TEXT("TAB    LOCAL LOG ONLY"),96,547,17,Mint);
            Text(Video ? TEXT("Records game window and game audio from launch.") : TEXT("F3    Enable OBS video + live Mock"),96,590,15,Ice);
            Text(TEXT("F2    Stop and save to Saved/PsyUnreal"),96,628,14,Dim);
            Text(TEXT("ENTER    APPLY           ESC    CANCEL"),96,680,17,Sun);
        }
    }
    else
    {
        for(int I=0;I<32;++I) Rect(0,I*4,1600,4,C(.001f,.005f,.018f,.84f*(1-I/32.f)));
        Badge(44,42,Sky);
        Text(TEXT("RIFT RUN"),96,31,24,Ice,false,true);
        Text(TEXT("PORT MERIDIAN"),47,81,12,Dim);
        Text(FString::Printf(TEXT("%06d"),Run.Score),800,17,35,Ice,true,true);
        Text(FString::Printf(TEXT("%03d   SPARKS LEFT"),Run.Remaining),800,78,12,Sun,true);
        Text(TEXT("HULL"),1380,42,14,Dim);
        for(int I=0;I<3;I++) Rect(1452+I*38,44,30,16,I<Run.Lives ? Sun : C(.15f,.15f,.15f));
        if (P->Log->IsRecording() && P->Mode!=ECapture::Video) Text(P->Mode==ECapture::Bridge ? TEXT("BRIDGE MOCK") : P->Mode==ECapture::Offline ? TEXT("LOG + MOCK") : TEXT("LOG ON"),1420,80,12,Mint);
        if (Run.Boost)
        {
            Rect(550,130,500,6,Ink);
            Rect(550,130,500*Run.Boost/360.f,6,Mint);
            Text(TEXT("OVERDRIVE"),800,150,14,Mint,true);
        }
        Rect(0,840,1600,60,C(.002f,.006f,.021f,.87f));
        Text(TEXT("HOLD WASD   /   ARROWS"),46,858,14,Ice);
        Text(P->bWide ? TEXT("V    CHASE CAM") : TEXT("V    MAP VIEW"),370,858,14,Sky);
        Text(P->bLow ? TEXT("C    CHASE CAM") : TEXT("C    LOW CAM"),630,858,14,Sky);
        Text(TEXT("SPACE    PAUSE"),890,858,14,Ice);
        Text(TEXT("ESC    MENU"),1170,858,14,Dim);
        Text(TEXT("Q    QUIT"),1440,858,14,Sun);
        if (State==EScreen::Ready)
        {
            Rect(555,700,490,64,C(.003f,.012f,.038f,.92f));
            Text(Run.Tick ? TEXT("HULL LOST   /   STEER TO RETRY") : TEXT("HOLD TO MOVE  /  RELEASE TO STOP"),800,716,17,Sun,true,true);
        }
        if (State==EScreen::Won || State==EScreen::Lost || State==EScreen::Paused)
        {
            Rect(0,0,1600,900,C(.001f,.004f,.015f,.56f));
            Rect(488,315,624,255,C(.003f,.012f,.038f,.94f));
            Rect(488,315,624,4,Sky);
            Text(State==EScreen::Paused ? TEXT("PAUSED") : State==EScreen::Won ? TEXT("PORT CLEAR") : TEXT("SIGNAL LOST"),800,354,46,Ice,true,true);
            Text(State==EScreen::Paused ? TEXT("SPACE    RESUME") : TEXT("ENTER    NEW RUN"),800,463,18,Sun,true);
            Text(TEXT("F2    MAIN MENU"),800,515,13,Dim,true);
        }
    }
    if (P->Mode==ECapture::Video && P->Log->IsRecording())
    {
        Rect(1368,76,190,38,Ink);
        Rect(1381,88,13,13,C(1,.015f,.04f));
        Text(P->Log->GetBridgeState()==EPsyBridgeState::Connecting ? TEXT("OBS SETUP") : TEXT("REC   /   OBS"),1408,82,14,Ice);
        if (P->Clock<P->CueUntil)
        {
            Rect(42,120,172,54,P->CueCode==241 ? Mint : Sun);
            Text(P->CueCode==241 ? TEXT("SYNC   241") : TEXT("SYNC   242"),128,132,17,Ink,true);
        }
    }
    if (P->Clock<P->NoticeUntil)
    {
        Rect(530,784,540,50,C(.002f,.012f,.036f,.96f));
        Text(P->Notice,800,797,15,Ice,true);
    }
}
