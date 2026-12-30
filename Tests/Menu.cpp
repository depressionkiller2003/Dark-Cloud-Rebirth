#include "MenuFrameLimit.h"
#include "MenuRenderScale.h"
#include "RebirthCameraSettings.h"
#include <cassert>
#include <initializer_list>

int main() {
    FRebirthMenuFrameLimit limit;
    assert(limit.Apply(144) == 60);
    assert(limit.Release(60) == 144);
    assert(limit.Apply(30) == 30);
    assert(limit.Release(30) == 30);
    assert(limit.Apply(0) == 60);
    assert(limit.Release(45) == 45);
    static_assert(RebirthCamera::Distance(-1) == 1 && RebirthCamera::Distance(3) == 1);
    static_assert(RebirthCamera::ArmLength(0) < RebirthCamera::ArmLength(1));
    static_assert(RebirthCamera::ArmLength(1) < RebirthCamera::ArmLength(2));
    static_assert(RebirthCamera::FromFraction(-0.1f) == 60);
    static_assert(RebirthCamera::FromFraction(0.5f) == 80);
    static_assert(RebirthCamera::FromFraction(1.1f) == 100);
    for (int degrees = 60; degrees <= 100; ++degrees)
        assert(RebirthCamera::FromFraction(RebirthCamera::Fraction(degrees)) == degrees);
    for (int row : {0, 2}) {
        assert(RebirthCamera::Adjust(row, 2, 1) == 0);
        assert(RebirthCamera::Adjust(row, 0, -1) == 2);
        assert(RebirthCamera::Adjust(row + 1, 60, -1) == 60);
        assert(RebirthCamera::Adjust(row + 1, 100, 1) == 100);
    }
    using namespace RebirthRenderScale;
    static_assert(IsAuto(0));
    static_assert(Adjust(Auto, -1, 50, 100) == 95);
    static_assert(Adjust(Auto, 1, 50, 100) == 100);
    static_assert(Adjust(100, 1, 50, 100) == Auto);
    static_assert(Adjust(50, -1, 50, 100) == Auto);
    static_assert(Adjust(71, 1, 50, 100) == 76);
}
