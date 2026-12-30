#include "MenuFrameLimit.h"
#include "MenuRenderScale.h"
#include <cassert>

int main() {
    FRebirthMenuFrameLimit limit;
    assert(limit.Apply(144) == 60);
    assert(limit.Release(60) == 144);
    assert(limit.Apply(30) == 30);
    assert(limit.Release(30) == 30);
    assert(limit.Apply(0) == 60);
    assert(limit.Release(45) == 45);
    using namespace RebirthRenderScale;
    static_assert(IsAuto(0));
    static_assert(Adjust(Auto, -1, 50, 100) == 95);
    static_assert(Adjust(Auto, 1, 50, 100) == 100);
    static_assert(Adjust(100, 1, 50, 100) == Auto);
    static_assert(Adjust(50, -1, 50, 100) == Auto);
    static_assert(Adjust(71, 1, 50, 100) == 76);
}
