"""Write-back shadows stay within the VRAM budget and reuse committed blocks under pressure."""

import argparse
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]

FIXTURE = r'''
#include <cassert>
#include <cstdio>
#include "wb_shadow_budget.h"
using namespace mkwvk::wb_shadow_budget;

int main() {
    constexpr auto m = kMiB;
    constexpr auto cap = 600 * m;
    assert(admit(3800*m, 4900*m, 400*m, 64*m, 40*m, cap, true) == Admission::Normal);
    assert(admit(4676*m, 4822*m, 700*m, 32*m, 64*m, cap, true) == Admission::ExistingBlock);
    assert(admit(4676*m, 4822*m, 32*m, 32*m, 64*m, cap, true) == Admission::Deny);
    assert(admit(4676*m, 4822*m, 90*m, 32*m, 64*m, cap, true) == Admission::Deny);
    assert(admit(4676*m, 4822*m, 700*m, 80*m, 64*m, cap, true) == Admission::Deny);
    assert(admit(4676*m, 4822*m, 700*m, 32*m, 64*m, cap, false) == Admission::Deny);
    assert(admit(4676*m, 4822*m, 700*m, 0, 64*m, 0, true) == Admission::Deny);
    assert(admit(4770*m, 4822*m, 700*m, 32*m, 64*m, cap, true) == Admission::Deny);
    assert(admit(4850*m, 4822*m, 700*m, 32*m, 64*m, cap, true) == Admission::Deny);
    assert(admit(0, 0, 0, 0, 64*m, cap, true) == Admission::Normal);
    assert(pressure_limit(4676*m, 4822*m, 700*m, 96*m, true) == 96*m);
    assert(pressure_limit(4676*m, 4822*m, 700*m, cap, true) == 4822*m/40);
    assert(pressure_limit(4676*m, 4822*m, 700*m, cap, false) == 0);
    assert(pressure_limit(4676*m, 4822*m, 100*m, cap, true) == 0);
    assert(pressure_limit(4676*m, 4700*m, 700*m, cap, true) == 0);
    std::puts("PASS: write-back shadows retain bounded VRAM and only reuse committed blocks at high pressure");
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="clang++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="wb-shadow-budget-") as work:
        src, exe = Path(work) / "fixture.cpp", Path(work) / "fixture.exe"
        src.write_text(FIXTURE, encoding="utf-8")
        subprocess.run([args.cxx, "-std=c++17", "-I", str(ROOT / "gpu" / "vk"), str(src), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    main()
