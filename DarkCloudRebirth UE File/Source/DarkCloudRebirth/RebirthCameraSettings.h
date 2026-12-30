#pragma once

namespace RebirthCamera
{
    constexpr int MinFOV = 60, MaxFOV = 100;
    constexpr int Distance(int Index) { return Index < 0 || Index > 2 ? 1 : Index; }
    constexpr int FOV(int Degrees) { return Degrees < MinFOV ? MinFOV : Degrees > MaxFOV ? MaxFOV : Degrees; }
    constexpr float Fraction(int Degrees) { return float(FOV(Degrees)-MinFOV)/(MaxFOV-MinFOV); }
    constexpr int FromFraction(float T)
    {
        return T <= 0 ? MinFOV : T >= 1 ? MaxFOV : MinFOV + int(T*(MaxFOV-MinFOV)+.5f);
    }
    constexpr int Adjust(int Row, int Value, int Direction)
    {
        return Row % 2 ? FOV(Value+Direction) : (Distance(Value)+Direction+3)%3;
    }
    constexpr float ArmLength(int Index)
    {
        return Distance(Index) == 0 ? 170.f : Distance(Index) == 1 ? 290.f : 430.f;
    }
}
