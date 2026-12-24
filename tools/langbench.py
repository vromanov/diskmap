"""Runs each task of `langbench` in every version, in turns, and prints the median times and peak memory.

Windows: py tools/langbench.py [ROUNDS] [TASK...]
Linux:   python3 tools/langbench.py [ROUNDS] [TASK...]
"""

import os
import statistics
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "out" / "langbench"
TASKS = ("hash", "collatz", "sort", "table", "trees", "matrix", "locks")
VERSIONS = ("rust-usual", "rust-mimalloc", "rust-checked", "rattle-checked", "rattle-unchecked")
IS_WINDOWS = os.name == "nt"


@dataclass(frozen=True)
class Run:
    check: str
    work_ms: float
    peak_mb: float


def peak_mb(process: subprocess.Popen[str]) -> float:
    """The most memory that a process had. On Windows its handle still knows after the end; Linux says it at the end."""
    if not IS_WINDOWS:
        _, status, usage = os.wait4(process.pid, 0)
        process.returncode = os.waitstatus_to_exitcode(status)
        return usage.ru_maxrss / 1024
    import ctypes
    from ctypes import wintypes

    process.wait(timeout=60)
    # PROCESS_MEMORY_COUNTERS: two 32-bit numbers and eight of the size of a pointer, of which the first is the peak.
    counters = (ctypes.c_size_t * 9)(72)
    ctypes.windll.psapi.GetProcessMemoryInfo(wintypes.HANDLE(int(process._handle)), counters, 72)
    return counters[1] / 2**20


def run(version: str, task: str) -> Run:
    program = OUT / (f"{version}.exe" if IS_WINDOWS else version)
    process = subprocess.Popen([program, task], stdout=subprocess.PIPE, text=True)
    assert process.stdout is not None
    output = process.stdout.read()
    memory = peak_mb(process)
    if process.returncode != 0:
        raise RuntimeError(f"{version} {task} ended with {process.returncode}")
    values = dict(line.split() for line in output.splitlines())
    return Run(values["check"], int(values["work_us"]) / 1000, memory)


def main() -> None:
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 3
    tasks = sys.argv[2:] or TASKS
    print(f"{'Windows' if IS_WINDOWS else 'Linux'}, median of {rounds}: work in ms (fastest run), peak memory in MB")
    print(f"{'task':<9}" + "".join(f"{version:>25}" for version in VERSIONS))
    for task in tasks:
        runs: dict[str, list[Run]] = {version: [] for version in VERSIONS}
        for index in range(rounds):
            turn = index % len(VERSIONS)
            for version in VERSIONS[turn:] + VERSIONS[:turn]:
                runs[version].append(run(version, task))
        cells = []
        for done in runs.values():
            times = [r.work_ms for r in done]
            memory = statistics.median(r.peak_mb for r in done)
            cells.append(f"{statistics.median(times):>9.1f} ({min(times):>6.1f}){memory:>6.0f} MB")
        print(f"{task:<9}" + "".join(f"{cell:>25}" for cell in cells), flush=True)
        if len({r.check for done in runs.values() for r in done}) != 1:
            print(f"  DIFFERENT ANSWERS: { {version: done[0].check for version, done in runs.items()} }")


main()
