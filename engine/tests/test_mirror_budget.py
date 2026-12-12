"""Verify the measured Quadro mirror cap and preservation of explicit overrides."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from srccut import block

RUN_ALL_ARGS = ["--cxx", "{cxx}"]
ROOT = Path(__file__).resolve().parents[1]

FIXTURE = r"""
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string_view>

#ifndef _WIN32
#define _WIN32 1
#endif

constexpr int VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU = 2;
struct { struct { unsigned vendorID, deviceID; int deviceType; } props; } dev{{0x10de, 0x1f36, 2}};
struct { int mirror_mb; } opts{3072};
constexpr uint64_t MiB = 1ull << 20;
bool fits = true;
bool preset_caps_memory() { return fits; }
uint64_t device_vram_bytes() { return 6144 * MiB; }

/* BUDGET */

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const std::string_view mode = argv[1];
    if (mode == "other-device") dev.props.deviceID = 0x1f37;
    if (mode == "other-vendor") dev.props.vendorID = 0x1002;
    if (mode == "integrated") dev.props.deviceType = 1;
    if (mode == "small-preset") opts.mirror_mb = 512;
    if (mode == "no-preset") opts.mirror_mb = 0;
    if (mode == "preset-does-not-apply") fits = false;
    return mirror_budget() / MiB == std::strtoull(argv[2], nullptr, 10) ? 0 : 1;
}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="clang++")
    args = parser.parse_args()
    source = (ROOT / "gpu/vk/vk_memory.cpp").read_text(encoding="utf-8")
    code = FIXTURE.replace("/* BUDGET */", block(source, "uint64_t mirror_budget()"))
    env = {key: value for key, value in os.environ.items() if key != "RX_VK_MIRROR_MB"}
    cases = (
        ("quadro", 1024, None),
        ("small-preset", 512, None),
        ("no-preset", 768, None),
        ("preset-does-not-apply", 768, None),
        ("other-device", 3072, None),
        ("other-vendor", 3072, None),
        ("integrated", 3072, None),
        ("quadro", 1536, "1536"),
        ("quadro", 0, "0"),
    )
    with tempfile.TemporaryDirectory(prefix="mirror-budget-") as temp:
        cpp, exe = Path(temp) / "fixture.cpp", Path(temp) / "fixture.exe"
        cpp.write_text(code, encoding="utf-8")
        subprocess.run([args.cxx, "-std=c++20", "-O1", "-Wall", "-Wextra", "-Werror",
                        str(cpp), "-o", str(exe)], check=True)
        for mode, expected, override in cases:
            run_env = env if override is None else {**env, "RX_VK_MIRROR_MB": override}
            subprocess.run([str(exe), mode, str(expected)], env=run_env, check=True, timeout=15)
    print("Quadro mirror budget and explicit overrides: OK")


if __name__ == "__main__":
    main()
