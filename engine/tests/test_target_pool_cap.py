"""(Ported from Longshot 1db4c290, #994.) The render target pool's default bound (gpu/vk/target_pool.h): a twelfth of the driver's allowance, from 256 to 768 MB.

Compiles the header with a small fixture and checks the bound at the allowances it is meant for: unknown (0) and small cards stay
at the old 256 MB, an 8 GB card's allowance gets about a twelfth, a 12 GB card's and anything larger 768 MB.

python tests/test_target_pool_cap.py [--cxx clang++]
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]

FIXTURE = r'''#include <cstdio>
#include "target_pool.h"
using mkwvk::target_pool::default_mb;
using mkwvk::target_pool::critical_reuse_cap;
using mkwvk::target_pool::image_block_bytes;
static int fails;
static void expect(unsigned long long allowed_mb, unsigned long long want) {
    const unsigned long long got = default_mb(allowed_mb << 20);
    if (got != want) { std::printf("FAIL: allowance %llu MB: %llu MB, expected %llu\n", allowed_mb, got, want); fails++; }
}
static void expect_critical(unsigned cap, unsigned used, unsigned allowed, unsigned free, unsigned want) {
    constexpr uint64_t mib = 1ull << 20;
    const uint64_t got = critical_reuse_cap(cap * mib, used * mib, allowed * mib, free * mib);
    if (got != want * mib) {
        std::printf("FAIL: critical reuse cap %llu MB, expected %u\n", (unsigned long long)(got / mib), want);
        fails++;
    }
}
int main() {
    constexpr uint64_t mib = 1ull << 20;
    if (image_block_bytes(128 * mib, 6144 * mib, true, false) != 64 * mib ||
        image_block_bytes(128 * mib, 8192 * mib, true, false) != 128 * mib ||
        image_block_bytes(128 * mib, 6144 * mib, false, false) != 128 * mib ||
        image_block_bytes(96 * mib, 6144 * mib, true, true) != 96 * mib ||
        image_block_bytes(128 * mib, 0, true, false) != 128 * mib) {
        std::puts("FAIL: render-target block sizing");
        fails++;
    }
    if (default_mb(0) != 256) { std::printf("FAIL: an unknown allowance: %llu MB\n", (unsigned long long)default_mb(0)); fails++; }
    expect(2048, 256);    // (a 4 GB laptop card's allowance and less: the old bound)
    expect(3300, 275);
    expect(7000, 583);    // (an 8 GB card)
    expect(9500, 768);    // (a 12 GB card with other programs open)
    expect(11229, 768);
    expect(23000, 768);   // (a 24 GB card: no more than 768)
    expect_critical(410, 4981, 4920, 491, 64);
    expect_critical(410, 5045, 4920, 388, 0);   // Live allocations already above the reserve.
    expect_critical(410, 4917, 4425, 485, 0);   // A large driver-budget drop still drains the pool.
    expect_critical(120, 4000, 4000, 265, 25);  // Limit reuse to the remaining reserve.
    expect_critical(120, 4000, 4000, 500, 30);  // Preserve smaller opt-in caps.
    expect_critical(0, 4981, 4920, 491, 0);     // Explicitly disabled.
    if (!fails) std::puts("PASS: normal and critical render target pool limits");
    return fails ? 1 : 0;
}
'''


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--cxx", default="clang++", help="C++ compiler")
    a = p.parse_args()
    cxx = shutil.which(a.cxx)
    if not cxx:
        raise SystemExit("test_target_pool_cap: no C++ compiler %r (pass --cxx)" % a.cxx)
    with tempfile.TemporaryDirectory(prefix="target-pool-cap-") as temp:
        d = Path(temp)
        src, exe = d / "fixture.cpp", d / "fixture.exe"
        src.write_text(FIXTURE, encoding="utf-8")
        subprocess.run([cxx, "-std=c++17", "-O2", "-I", str(ROOT / "gpu" / "vk"), str(src), "-o", str(exe)], check=True)
        result = subprocess.run([str(exe)], capture_output=True, text=True)
        print(result.stdout, end="")
        if result.returncode:
            raise SystemExit("test_target_pool_cap: failed")


if __name__ == "__main__":
    main()
