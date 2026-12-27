#include "cpu/ppc_ops.h"
#include <cassert>
#include <cstdio>

// The game's JobSkin path packs into guest lane zero (rotation three).
// Test the result and the three preserved lanes for every rotation.
static void check(int x, int y, int z, int w, uint32_t expected) {
    PPCu32x4 start{0x12345678, 0x89ABCDEF, 0xDEADBEEF, 0xAAAAAAAA};
    PPCu32x4 in{ppc_biased(w), ppc_biased(z), ppc_biased(y), ppc_biased(x)};
    for (unsigned rotate = 0; rotate < 4; ++rotate) {
        PPCu32x4 out = (PPCu32x4)ppc_vpkd3d((PPCVec)start, (PPCVec)in, 2, 1, rotate);
        for (unsigned lane = 0; lane < 4; ++lane)
            assert(out[lane] == (lane == rotate ? expected : start[lane]));
    }
}

int main() {
    check(0, 0, 0, 0, 0);
    check(511, 0, 0, 0, 0x000001FF);
    check(0, -511, 0, 0, 0x00080400);
    check(0, 0, -1, 1, 0x7FF00000);
    check(-1, -1, -1, 3, 0xFFFFFFFF);
    check(-900, 900, 0, 4, 0xC007FE01);
    std::puts("Packed normal and lane checks passed.");
}
