#include "Circuit.h"

namespace Circuit
{
FRun::FRun()
{
    for (int I=0; I<TileCount; ++I)
    {
        const char Tile = Rows[I/W][I%W];
        Gems[I] = Tile == '.' || Tile == '*';
        Remaining += Gems[I];
    }
    ResetShips();
}

void FRun::ResetShips()
{
    Request = Fallback = Boost = Chain = 0;
    Facing = East;
    Shield = 90;
    Pilot = FShip{};
    for (int I=0; I<3; ++I)
    {
        LastDir[I] = 0;
        Drones[I] = FShip{Hangar[I], 0, 0, float(45 + I*50)};
    }
}

void FRun::Steer(int Dir, int Previous)
{
    Request = Dir;
    Fallback = Previous;
    if (!Dir) return;
    if (Pilot.Dir && Dir == -Pilot.Dir)
    {
        Pilot.Tile += Pilot.Dir;
        Pilot.Dir = Dir;
        Pilot.Progress = 1 - Pilot.Progress;
        Facing = Dir;
    }
    else if (Pilot.Dir && Dir != Pilot.Dir && Pilot.Progress <= .34f && Open(Pilot.Tile+Dir))
    {
        // Accept a slightly late turn at the intersection just passed.
        Pilot.Dir = 0;
        Pilot.Progress = 0;
    }
}

int FRun::Route(int Index) const
{
    const int Here = Drones[Index].Tile;
    int Target = Pilot.Tile;
    // Chase, cut off the next junction, or guard the far side of the circuit.
    if (!Boost && Index == 1)
        for (int I=0; I<3 && Open(Target+Facing); ++I) Target += Facing;
    if (!Boost && Index == 2 && (Tick/300)%2 == 0)
        Target = (Pilot.Tile%W < W/2) ? 11*W+15 : 11*W+1;
    int Dist[TileCount], Queue[TileCount];
    for (int& D : Dist) D = -1;
    Dist[Target] = 0;
    Queue[0] = Target;
    int Tail = 1;
    for (int Head=0; Head<Tail; ++Head)
    {
        int Cell = Queue[Head];
        for (int D : Directions)
            if (Open(Cell+D) && Dist[Cell+D] == -1)
            {
                Dist[Cell+D] = Dist[Cell]+1;
                Queue[Tail++] = Cell+D;
            }
    }
    int Choice = 0, Best = -10000;
    for (int D : Directions)
    {
        if (!Open(Here+D)) continue;
        int Value = (Boost ? 1 : -1)*Dist[Here+D];
        if (D == -LastDir[Index]) Value -= 1000;
        if (Value > Best) { Best = Value; Choice = D; }
    }
    return Choice;
}

void FRun::Step(TFunctionRef<void(const TCHAR*, int, int)> Event)
{
    if (!Lives || !Remaining) return;
    ++Tick;
    if (Shield) --Shield;
    if (Boost && !--Boost) Event(TEXT("nova_end"),0,-1);
    if (Request && !Pilot.Dir)
    {
        if (Open(Pilot.Tile+Request)) Pilot.Dir = Facing = Request;
        else if (Fallback && Open(Pilot.Tile+Fallback)) Pilot.Dir = Facing = Fallback;
    }
    if (Request) Pilot.Move(5);
    const int Tile = Pilot.Tile;
    if (Pilot.Progress == 0 && Gems[Tile])
    {
        Gems[Tile] = false;
        --Remaining;
        bool Nova = Rows[Tile/W][Tile%W] == '*';
        Score += Nova ? 50 : 10;
        if (Nova) { Boost = Hz*6; Chain = 0; }
        Event(Nova ? TEXT("nova_pickup") : TEXT("spark_pickup"),Nova ? 20 : 0,Tile);
        if (!Remaining)
        {
            Event(TEXT("level_clear"),40,-1);
            Event(TEXT("game_won"),42,-1);
            return;
        }
    }
    for (int I=0; I<3; ++I)
    {
        auto& Ship = Drones[I];
        if (Ship.Sleep > 0) { --Ship.Sleep; continue; }
        if (!Ship.Dir) Ship.Dir = LastDir[I] = Route(I);
        Ship.Move(Boost ? 2.5f : (I==0 ? 4.f : 3.75f));
        if ((Ship.XY()-Pilot.XY()).SizeSquared() > .48) continue;
        if (Boost)
        {
            Score += 200 * ++Chain;
            Ship = FShip{Hangar[I],0,0,180};
            LastDir[I]=0;
            Event(TEXT("drone_disabled"),21,I);
        }
        else if (!Shield)
        {
            --Lives;
            Event(TEXT("life_lost"),22,I);
            if (!Lives) Event(TEXT("game_over"),41,I);
            else ResetShips();
            return;
        }
    }
}
}
