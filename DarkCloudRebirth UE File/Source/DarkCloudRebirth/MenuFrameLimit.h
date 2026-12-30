#pragma once

// A temporary runtime ceiling. Never write the menu rate into GameUserSettings.
class FRebirthMenuFrameLimit
{
public:
    static constexpr float Ceiling = 60.0f;

    // Call on menu entry or immediately after Unreal applies new graphics settings.
    constexpr float Apply(float ActiveLimit)
    {
        BeforeMenu = ActiveLimit;
        bApplied = true;
        return ActiveLimit > 0.f && ActiveLimit < Ceiling ? ActiveLimit : Ceiling;
    }

    constexpr float Release(float ActiveLimit)
    {
        // Leave a subsequent external limit alone, e.g. a profiling command.
        const bool bRestore = bApplied && ActiveLimit == Ceiling;
        bApplied = false;
        return bRestore ? BeforeMenu : ActiveLimit;
    }

private:
    float BeforeMenu = 0.f;
    bool bApplied = false;
};
