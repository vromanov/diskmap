"""Runs both programs on the same work, in turns, and prints the median time and memory of each.

py tools/bench.py [RUNS] [FOLDER]
"""

import ctypes
import statistics
import subprocess
import sys
import time
from ctypes import wintypes
from dataclasses import dataclass
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "out"
VERSIONS = ("rust", "rattle")


class Memory(ctypes.Structure):
    """PROCESS_MEMORY_COUNTERS."""

    _fields_ = [("cb", wintypes.DWORD), ("faults", wintypes.DWORD)] + [
        (name, ctypes.c_size_t)
        for name in ("peak_set", "set", "peak_paged", "paged", "peak_nonpaged", "nonpaged", "pagefile", "peak_pagefile")
    ]


@dataclass(frozen=True)
class Run:
    wall: float
    cpu: float
    peak_mb: float
    values: dict[str, int]


def run(version: str, arguments: list[str]) -> Run:
    start = time.perf_counter()
    process = subprocess.Popen([OUT / f"diskmap-{version}.exe", *arguments], stdout=subprocess.PIPE, text=True)
    output, _ = process.communicate(timeout=120)
    wall = time.perf_counter() - start
    if process.returncode != 0:
        raise RuntimeError(f"{version} {arguments} ended with {process.returncode}")
    handle = wintypes.HANDLE(int(process._handle))
    memory = Memory(cb=ctypes.sizeof(Memory))
    ctypes.windll.psapi.GetProcessMemoryInfo(handle, ctypes.byref(memory), memory.cb)
    times = [wintypes.FILETIME() for _ in range(4)]
    ctypes.windll.kernel32.GetProcessTimes(handle, *map(ctypes.byref, times))
    cpu = sum((t.dwHighDateTime << 32 | t.dwLowDateTime) for t in times[2:]) / 1e7
    values = {name: int(value) for name, value in (line.split() for line in output.splitlines())}
    return Run(wall, cpu, memory.peak_set / 2**20, values)


def main() -> None:
    runs = int(sys.argv[1]) if len(sys.argv) > 1 else 5
    folder = sys.argv[2] if len(sys.argv) > 2 else "C:/Program Files"
    works = {
        "start and end": ["--layout", "1", "1"],
        "scan, 8 threads": ["--scan", folder, "8"],
        "scan, 1 thread": ["--scan", folder, "1"],
        "cut 1000 x 5000": ["--layout", "1000", "5000"],
        "cut 100000 x 60": ["--layout", "100000", "60"],
    }
    for version in VERSIONS:
        run(version, works["scan, 8 threads"])  # Fills Windows' cache.
    print(f"{'work':<17}{'version':<9}{'wall s':>9}{'min..max':>16}{'cpu s':>8}{'peak MB':>9}   inside, ms")
    for name, arguments in works.items():
        results: dict[str, list[Run]] = {version: [] for version in VERSIONS}
        for index in range(runs):
            for version in VERSIONS if index % 2 else reversed(VERSIONS):
                results[version].append(run(version, arguments))
        for version, done in results.items():
            walls = [r.wall for r in done]
            inside = {
                key: statistics.median(r.values[key] for r in done) / 1000 for key in done[0].values if key.endswith("_us")
            }
            print(
                f"{name:<17}{version:<9}{statistics.median(walls):>9.3f}{min(walls):>8.3f}..{max(walls):<6.3f}"
                f"{statistics.median(r.cpu for r in done):>8.3f}{statistics.median(r.peak_mb for r in done):>9.1f}   "
                + ", ".join(f"{key[:-3]} {value:.2f}" for key, value in inside.items())
            )
        answers = {tuple((k, v) for k, v in r.values.items() if not k.endswith("_us")) for v in VERSIONS for r in results[v]}
        if len(answers) != 1:
            print(f"  DIFFERENT ANSWERS: {answers}")


main()
