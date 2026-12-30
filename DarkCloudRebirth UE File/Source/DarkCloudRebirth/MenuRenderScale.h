#pragma once

namespace RebirthRenderScale
{
    // UE's sg.ResolutionQuality = 0 delegates to the project's screen percentage.
    constexpr float Auto = 0.f;
    constexpr float Step = 5.f;

    constexpr bool IsAuto(float Value)
    {
        return !(Value > 0.f);
    }

    constexpr float Adjust(float Current, int Direction, float Minimum, float Maximum)
    {
        if (Direction == 0) return Current;
        const float Floor = Minimum > Step ? Minimum : Step;
        if (IsAuto(Current))
            return Direction > 0 || Maximum - Step < Floor ? Maximum : Maximum - Step;

        // Keep the engine's exact preset values (e.g. 71 and 87) until edited.
        if (Direction > 0)
        {
            if (Current >= Maximum) return Auto;
            return Current + Step > Maximum ? Maximum : Current + Step;
        }
        if (Current <= Floor) return Auto;
        return Current - Step < Floor ? Floor : Current - Step;
    }
}
