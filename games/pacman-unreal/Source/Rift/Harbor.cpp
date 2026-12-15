#include "RiftMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Circuit;

namespace
{
using FTint = FLinearColor;
using MID = UMaterialInstanceDynamic;
using V = FVector;
using R = FRotator;
const FTint Aqua(.015f, .62f, 1);
const FTint Amber(1,.37f,.026f);
const FTint Pink(1,.022f,.22f);
const FTint Ink(.015f,.031f,.079f);
const FTint WhiteIce(.57f,.85f,1);
const FTint Enemy[] = {Pink,FTint(.45f,.07f,1),FTint(.02f,1,.7f)};

V At(FVector2D P,double Z=0)
{
    return V(6-P.Y,P.X-8,0)*200 + V(0,0,Z);
}

template<class T>
T* Part(AActor* Actor)
{
    auto* Item=NewObject<T>(Actor);
    Item->SetMobility(EComponentMobility::Movable);
    if (Actor->GetRootComponent()) Item->SetupAttachment(Actor->GetRootComponent());
    else Actor->SetRootComponent(Item);
    Item->RegisterComponent();
    return Item;
}

FTransform Shape(V P,V Size,R Rot=R::ZeroRotator)
{
    return FTransform(Rot,P,Size/100.);
}

// Batch the repeated solids per hull, mesh and material. All dimensions are cm.
struct FKit
{
    UStaticMesh* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    UStaticMesh* Drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UMaterialInterface* Enamel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/M_Enamel.M_Enamel"));
    TArray<UInstancedStaticMeshComponent*> Batches;
    MID* Paint(AActor* Actor,FTint Base,FTint Glow=FTint::Black,float Grain=.29f,float Metal=.45f,UMaterialInterface* Surface=nullptr)
    {
        auto* Mat=MID::Create(Surface ? Surface : Enamel,Actor);
        Mat->SetVectorParameterValue(TEXT("Paint"),Base);
        Mat->SetVectorParameterValue(TEXT("Light"),Glow);
        Mat->SetScalarParameterValue(TEXT("Grain"),Grain);
        Mat->SetScalarParameterValue(TEXT("Metal"),Metal);
        return Mat;
    }
    UInstancedStaticMeshComponent* Add(AActor* Actor,UStaticMesh* Mesh,MID* Mat,V P,V Size,R Rot=R::ZeroRotator)
    {
        UInstancedStaticMeshComponent* Batch=nullptr;
        for (auto* B : Batches)
            if (B->GetOwner()==Actor && B->GetStaticMesh()==Mesh && B->GetMaterial(0)==Mat) { Batch=B; break; }
        if (!Batch)
        {
            Batch=Part<UInstancedStaticMeshComponent>(Actor);
            Batch->SetStaticMesh(Mesh);
            Batch->SetMaterial(0,Mat);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCastShadow(false);
            Batches.Add(Batch);
        }
        Batch->AddInstance(Shape(P,Size,Rot));
        return Batch;
    }
};

UPointLightComponent* Lamp(AActor* Owner,V Pos,FTint Tint,float Strength,float Reach)
{
    auto* L=Part<UPointLightComponent>(Owner);
    L->SetRelativeLocation(Pos);
    L->SetCastShadows(false);
    L->SetLightColor(Tint);
    L->SetIntensityUnits(ELightUnits::Candelas);
    L->SetIntensity(Strength);
    L->SetAttenuationRadius(Reach);
    L->SetSourceRadius(22);
    return L;
}
}

void ARiftPilot::ConstructHarbor()
{
    FKit K;
    auto Spawn=[&](){
        auto* A=GetWorld()->SpawnActor<AActor>();
        Part<USceneComponent>(A);
        return A;
    };
    Harbor=Spawn();
    auto* DeckMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/M_RainDeck.M_RainDeck"));
    auto* TowerMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/M_Tower.M_Tower"));
    checkf(K.Enamel && DeckMaterial && TowerMaterial,TEXT("Harbor materials are missing"));
    auto* Deck=K.Paint(Harbor,FTint(.035f,.065f,.113f),Ink*.08f,.20f,.48f,DeckMaterial);
    auto* Carbon=K.Paint(Harbor,Ink,Ink*.3f);
    auto* Panel=K.Paint(Harbor,FTint(.065f,.116f,.205f),Ink*.65f,.32f,.6f);
    auto* Silver=K.Paint(Harbor,WhiteIce,WhiteIce*.04f,.18f,.7f);
    Edge=K.Paint(Harbor,Ink,Aqua*3);
    auto* Gold=K.Paint(Harbor,Amber,Amber*6);
    auto* Spark=K.Paint(Harbor,Amber,FTint(4.8f,2.6f,.56f));
    auto* Nova=K.Paint(Harbor,WhiteIce,FTint(.3f,6,4));
    auto* Rose=K.Paint(Harbor,Pink,Pink*4);
    auto* Pin=K.Paint(Harbor,WhiteIce,WhiteIce*4);
    auto* Violet=K.Paint(Harbor,Ink,FTint(.68f,.08f,2.6f));
    auto* Dark=K.Paint(Harbor,FTint(.003f,.007f,.014f),Ink*.06f,.15f,.72f);
    auto Solid=[&](MID* Mat,V P,V S,R Rot=R::ZeroRotator){ K.Add(Harbor,K.Box,Mat,P,S,Rot); };
    Solid(Deck,V(0,0,-22),V(2650,3450,44));
    Solid(Carbon,V(0,0,-99),V(2690,3490,146));
    Solid(Violet,V(0,0,-60),V(2700,3500,9));
    for (int I=0; I<TileCount; ++I)
    {
        V P=At(FVector2D(I%W,I/W));
        if (Run.Gems[I])
        {
            bool Big=Rows[I/W][I%W]=='*';
            auto* Gem=Part<UStaticMeshComponent>(Harbor);
            Gem->SetStaticMesh(Big ? K.Box : K.Ball);
            Gem->SetMaterial(0,Big ? Nova : Spark);
            Gem->SetRelativeTransform(Shape(P+V(0,0,Big?56:35),V(Big?45:20),Big ? R(35,0,45) : R::ZeroRotator));
            Gem->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Gem->SetCastShadow(false);
            Gems[I]=Gem;
        }
        if (Open(I)) continue;
        const bool Outer=I<W || I>=TileCount-W || I%W==0 || I%W==W-1;
        double Z=Outer ? 90 : 66;
        Solid(Carbon,P+V(0,0,Z*.5f),V(199,199,Z));
        Solid(Panel,P+V(0,0,Z+1),V(195,195,5));
        Solid(Carbon,P+V(0,0,Z+4),V(181,181,3));
        for (int D : Directions)
        {
            if ((D==East && I%W==W-1) || (D==West && I%W==0) || !Open(I+D)) continue;
            V Normal(-D/W,D%W,0), Side(-Normal.Y,Normal.X,0);
            R Rot=Normal.Rotation();
            Solid(Edge,P+Normal*100+V(0,0,9),V(3,198,5),Rot);
            Solid(Outer ? Violet : Edge,P+Normal*96+V(0,0,Z+3),V(5,199,3),Rot);
            Solid(Panel,P+Normal*100+V(0,0,Z*.61f),V(4,178,Z*.44f),Rot);
            for (int J=-1;J<=1;++J)
                Solid(Outer ? Gold : Silver,P+Normal*103+Side*(J*11)+V(0,0,Z*.6f),V(2,4,14),Rot);
        }
        if (Outer && I%3==0)
        {
            Solid(Panel,P+V(0,0,108),V(34,34,42));
            Solid(Gold,P+V(0,0,132),V(30,30,8));
        }
    }

    // Harbor skyline, layered piers and a suspended maglev beyond the perimeter.
    FRandomStream Rand(1978);
    MID* Glass[4];
    FTint LightsOut[]={FTint(.4f,.74f,1),FTint(1,.39f,.14f),FTint(.14f,.35f,1),FTint(.74f,.31f,.72f)};
    for (int I=0;I<4;++I)
        Glass[I]=K.Paint(Harbor,Ink,LightsOut[I]*1.4f,.29f,.45f,TowerMaterial);
    Solid(Deck,V(0,0,-420),V(46000,46000,30));
    for (int Row=0;Row<3;++Row)
        for (int J=-16;J<=16;++J)
        {
            const double X=4300+Row*2300+Rand.FRandRange(-520,520);
            double Y=J*660+Rand.FRandRange(-125,125);
            double Height=Rand.FRandRange(460,2100)+Row*540;
            if (FMath::Abs(Y/X-.29)<.20) Height*=.28;
            const double Width=Rand.FRandRange(280,610);
            V P(X,Y,Height-430);
            if (J%5==0) P=V(Y,X,P.Z);
            if (J%5==1) P=V(Y,-X,P.Z);
            Solid(Glass[Rand.RandRange(0,3)],P-V(0,0,Height/2),V(Width,Width,Height));
            Solid(Panel,P,V(Width+22,Width+22,32));
            Solid(J%3==0 ? Rose : Edge,P-V(0,0,30),V(Width+3,Width+3,10));
            Solid(Carbon,P+V(0,0,65),V(Width*.72f,Width*.72f,130));
            if (J%2)
            {
                Solid(Silver,P+V(0,0,180),V(9,9,360));
                Solid(Rose,P+V(0,0,370),V(20));
            }
        }
    for (int J=-12;J<=12;++J) Solid(Panel,V(2750,J*760,-90),V(110,85,650));
    Solid(Carbon,V(2750,0,270),V(178,19000,84));
    Solid(Edge,V(2659,0,279),V(7,19000,9));
    Express=Spawn();
    for (int I=0;I<6;++I)
    {
        K.Add(Express,K.Box,Silver,V(0,I*520,0),V(134,503,113));
        K.Add(Express,K.Box,Dark,V(-68,I*520,5),V(5,500,67));
        for (int J=-3;J<=3;++J)
            K.Add(Express,K.Box,Gold,V(-73,I*520+J*68,6),V(4,55,46));
    }
    // Striped copper sun.
    for (int I=-15;I<=15;++I)
    {
        const double Radius=FMath::Sqrt(1.-I*I/256.)*1750;
        Solid(I>1 ? Gold : Rose,V(13400,3800,2020+I*107),V(55,2*Radius,73+I*2));
    }
    auto* Drops=K.Paint(Harbor,Ink,WhiteIce*.52f);
    auto* Flame=K.Paint(Harbor,Amber,Amber*3);
    for (int I=0;I<16;++I)
        Wake=K.Add(Harbor,K.Ball,Flame,V(0,0,-120),V(1));
    for (int I=0;I<440;++I)
        Rain=K.Add(Harbor,K.Box,Drops,V(Rand.FRandRange(-1700,2400),Rand.FRandRange(-2300,2300),Rand.FRandRange(-80,1950)),V(.55f,.55f,Rand.FRandRange(14,42)),R(0,0,13));
    auto* Fog=Part<UExponentialHeightFogComponent>(Harbor);
    Fog->SetFogDensity(.024f);
    Fog->SetFogHeightFalloff(.09f);
    Fog->SetFogInscatteringColor(FTint(.021f,.055f,.15f));
    Fog->SetStartDistance(1100);
    auto* KeyLight=Part<UDirectionalLightComponent>(Harbor);
    KeyLight->SetWorldRotation(R(-52,132,0));
    KeyLight->SetLightColor(FTint(.48f,.67f,1));
    KeyLight->SetIntensity(3.4f);
    KeyLight->SetCastShadows(false);
    for(int X=-1;X<=1;++X)
        for(int Y=-2;Y<=2;++Y)
            Lamp(Harbor,V(X*840,Y*720,240),(X+Y)%2 ? Aqua : FTint(.54f,.12f,1),12,670);

    // The player's winged skimmer and three separate survey drones.
    for (int I=0; I<4; ++I)
    {
        auto* Ship=Ships[I]=Spawn();
        const FTint Hue=I ? Enemy[I-1] : Amber;
        auto* Hull=K.Paint(Ship,Hue,Hue*.48f,.21f,.36f);
        auto* Neon=K.Paint(Ship,Hue,Hue*4.5f);
        Lights[I]=Lamp(Ship,V(0,0,28),Hue,20,315);
        auto Piece=[&](UStaticMesh* Mesh,MID* Mat,V P,V Size,R Rot=R::ZeroRotator){ K.Add(Ship,Mesh,Mat,P,Size,Rot); };
        if (!I)
        {
            Piece(K.Ball,Hull,V(5,0,0),V(142,85,53));
            Piece(K.Ball,Dark,V(12,0,17),V(87,63,40));
            Piece(K.Ball,Edge,V(18,0,26),V(58,44,25));
            Piece(K.Ball,Pin,V(50,0,2),V(53,32,13));
            for (int S : {-1,1})
            {
                Piece(K.Box,Hull,V(-9,S*43,0),V(33,78,15),R(0,S*42,0));
                Piece(K.Box,Hull,V(-18,S*52,8),V(80,17,19),R(8,0,0));
                Piece(K.Box,Dark,V(-46,S*47,18),V(53,10,30),R(-32,0,0));
                Piece(K.Box,Neon,V(-52,S*47,35),V(40,10,5),R(-32,0,0));
                Piece(K.Drum,Dark,V(-50,S*32,0),V(30,30,40),R(90,0,0));
                Piece(K.Ball,Pin,V(-75,S*32,0),V(25,22,22));
                Piece(K.Ball,Gold,V(-91,S*32,0),V(44,11,11));
            }
        }
        else
        {
            Piece(K.Ball,Hull,V(0,0,3),V(106,98,91));
            Piece(K.Ball,Dark,V(-15,0,8),V(98,103,62));
            Piece(K.Ball,Neon,V(-55,0,13),V(29,63,21));
            Piece(K.Ball,Pin,V(-68,0,15),V(9,21,16));
            Piece(K.Drum,Neon,V(0,0,-37),V(59,59,12));
            for (int S : {-1,1})
            {
                Piece(K.Box,Panel,V(0,S*54,0),V(40,23,65),R(0,0,S*22));
                Piece(K.Box,Neon,V(0,S*67,3),V(29,9,57),R(0,0,S*22));
                Piece(K.Box,Hull,V(0,S*37,39),V(23,12,48),R(0,0,S*32));
            }
        }
    }
    View=GetWorld()->SpawnActor<ACameraActor>();
    auto* Cam=View->GetCameraComponent();
    Cam->bConstrainAspectRatio=false;
    auto& PP=Cam->PostProcessSettings;
    PP.bOverride_AutoExposureMethod=true;
    PP.AutoExposureMethod=AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    PP.AutoExposureApplyPhysicalCameraExposure=false;
    PP.bOverride_AutoExposureBias=true;
    PP.AutoExposureBias=0;
    PP.bOverride_BloomIntensity=true;
    PP.BloomIntensity=.83f;
    PP.bOverride_VignetteIntensity=true;
    PP.VignetteIntensity=.38f;
    PP.bOverride_ScreenSpaceReflectionIntensity=true;
    PP.ScreenSpaceReflectionIntensity=100;
    PP.bOverride_ScreenSpaceReflectionQuality=true;
    PP.ScreenSpaceReflectionQuality=85;
    SetViewTarget(View);
}

void ARiftPilot::Animate(float Dt)
{
    const float T=Clock;
    const bool Title=Screen==EScreen::Title || Screen==EScreen::Study;
    const V Craft=At(Run.Pilot.XY(),(Title ? 106 : 63)+4*FMath::Sin(T*5));
    const bool Power=Run.Boost>0;
    for (int I=0;I<TileCount;++I)
    {
        if (!Gems[I]) continue;
        Gems[I]->SetVisibility(Run.Gems[I]);
        if (Rows[I/W][I%W]=='*') Gems[I]->SetRelativeRotation(R(35,T*90,45));
    }
    auto* Pilot=Ships[0];
    Pilot->SetActorLocation(Craft);
    R Desired=V(-Run.Facing/W,Run.Facing%W,0).Rotation();
    Pilot->SetActorRotation(Dt ? FMath::RInterpTo(Pilot->GetActorRotation(),Desired,Dt,18) : Desired);
    Wake->SetVisibility(Run.Tick>0 && Screen!=EScreen::Ready);
    for (int I=0;I<16;++I)
    {
        const double Size=I<Run.Tick && (Craft-Trail[I]).Size()<290 ? (16-I)*.84 : 0;
        Wake->UpdateInstanceTransform(I,Shape(Trail[I],V(Size)),false,I==15,true);
    }
    for (int I=0; I<3; ++I)
    {
        const auto& Bot=Run.Drones[I];
        auto* Ship=Ships[I+1];
        Ship->SetActorLocation(At(Bot.XY(),66+9*FMath::Sin(4*T+I)));
        Ship->SetActorRotation(R(8,18*FMath::Sin(T*1.6f+I),7*FMath::Cos(T*4+I)));
        Ship->SetActorScale3D(V(Bot.Sleep>0 && Run.Tick>0 && Screen==EScreen::Running ? .65f : 1));
        Lights[I+1]->SetLightColor(Power ? Aqua : Enemy[I]);
    }
    Edge->SetVectorParameterValue(TEXT("Light"),Power ? FTint(.1f,3.2f,1) : Aqua*2.3f);
    Express->SetActorLocation(V(2750,FMath::Fmod(T*800+6400,15000.f)-9000,378));
    Rain->SetRelativeLocation(V(0,FMath::Fmod(T*230,460.f),-FMath::Fmod(T*1000,900.f)));

    V Eye, Target;
    float Fov=62;
    if (Title)
    {
        Eye=Craft+V(-690,-340+42*FMath::Sin(T*.24f),234);
        Target=Craft+V(185,-160,104);
        Fov=64;
    }
    else if (bWide)
    {
        Eye=V(-675,0,4300);
        Target=V(0,0,0);
        Fov=68;
    }
    else if (bLow)
    {
        Eye=Craft+V(-680,-180,310);
        Target=Craft+V(175,36,95);
        Fov=75;
    }
    else
    {
        Eye=Craft+V(-1080,0,1090);
        Target=Craft+V(125,0,-40);
        Fov=70;
    }
    Eye.Z+=Kick*18*FMath::Sin(Clock*58);
    const float Blend=Dt ? 1-FMath::Exp(-Dt*9) : 1;
    View->SetActorLocation(FMath::Lerp(View->GetActorLocation(),Eye,Blend));
    View->SetActorRotation(FMath::RInterpTo(View->GetActorRotation(),(Target-Eye).Rotation(),Dt,9));
    if (!Dt) View->SetActorRotation((Target-Eye).Rotation());
    auto* Camera=View->GetCameraComponent();
    Camera->SetFieldOfView(FMath::Lerp(Camera->FieldOfView,Fov+(Power?4:0),Blend));
}
