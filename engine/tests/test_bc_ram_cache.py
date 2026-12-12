"""Exercise the RAM cache pressure limits, LRU order, and in-flight allocation bound."""
import argparse
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--bench", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="bc-ram-cache-") as temp:
        exe = Path(temp) / "bc_ram_cache.exe"
        subprocess.run([args.cxx, "-std=c++20", "-O2", "-Wall", "-Wextra", "-Werror",
                        str(ROOT / "tests/bc_ram_cache_test.cpp"), "-o", str(exe)], check=True)
        subprocess.run([str(exe), *(["--bench"] if args.bench else [])], check=True)


if __name__ == "__main__":
    main()
