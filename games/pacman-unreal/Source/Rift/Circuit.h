#pragma once

#include "CoreMinimal.h"

namespace Circuit
{
    constexpr int W = 17, H = 13, TileCount = W*H, Hz = 60;
    constexpr int North = -W, South = W, East = 1, West = -1;
    constexpr int Directions[] = { North, East, South, West };
    constexpr int Start = 9*W+8;
    constexpr int Hangar[] = { 3*W+8, 5*W+1, 5*W+15 };
    constexpr const char* Rows[] = {
        "#################",
        "#*....#...#....*#",
        "#.###.#.#.#.###.#",
        "#...#... ...#...#",
        "###.#.##.##.#.###",
        "# ....#...#.... #",
        "#.##....#....##.#",
        "#....##...##....#",
        "##.#.###.###.#.##",
        "#..#.... ...#...#",
        "#.###.#.###.#.#.#",
        "#*....#.......#*#",
        "#################"
    };
    inline bool Open(int I) { return I >= 0 && I < TileCount && Rows[I/W][I%W] != '#'; }

    struct FShip
    {
        int Tile = Start, Dir = 0;
        float Progress = 0, Sleep = 0;
        FVector2D XY() const
        {
            return FVector2D(Tile%W + (Dir%W)*Progress, Tile/W + (Dir/W)*Progress);
        }
        void Move(float Speed)
        {
            if (!Dir) return;
            Progress += Speed / Hz;
            if (Progress >= 0.99999f)
            {
                Tile += Dir;
                Progress = 0;
                Dir = 0;
            }
        }
    };

    struct FRun
    {
        FShip Pilot, Drones[3];
        bool Gems[TileCount] = {};
        int Remaining = 0, Score = 0, Lives = 3, Tick = 0, Facing = East, Request = 0;
        int LastDir[3] = {}, Fallback = 0;
        int Boost = 0, Shield = 0, Chain = 0;
        FRun();
        void ResetShips();
        void Steer(int Dir, int Previous = 0);
        int Route(int Index) const;
        void Step(TFunctionRef<void(const TCHAR*, int, int)> Event);
    };
}
