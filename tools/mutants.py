"""Breaks the sort in ten ways, and shows which of them the Rust tests notice.

py tools/mutants.py            runs the tests on each broken copy
py tools/mutants.py --write FOLDER    only writes the broken copies, as FOLDER/NAME/lib.rs
"""

import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path

KERNELS = Path(__file__).resolve().parent.parent / "langbench" / "kernels"
TIME_LIMIT = 20


@dataclass(frozen=True)
class Mutant:
    name: str
    meaning: str
    old: str
    new: str


MUTANTS = (
    Mutant("first-skipped", "insertion never compares with the first item", "while j > low && item", "while j > low + 1 && item"),
    Mutant("last-skipped", "insertion leaves the last item where it is", "while i <= high {", "while i < high {"),
    Mutant("item-lost", "insertion doesn't put the item back", "        items[j] = item;\n        i += 1;", "        i += 1;"),
    Mutant("swap-copies", "a swap copies one item over the other", "    items[j] = kept;", "    items[j] = items[i];"),
    Mutant("gap-after-cut", "one item between the two halves is forgotten", "low = j + 1;", "low = j + 2;"),
    Mutant("cut-too-low", "the upper half starts one item late", "sort_range(items, j + 1, high);", "sort_range(items, j + 2, high);"),
    Mutant("pair-ignored", "a list of two items is left as it is", "if items.len() > 1 {", "if items.len() > 2 {"),
    Mutant("runs-off-the-end", "the search for a large item doesn't stop at an equal one", "while items[i] < pivot {", "while items[i] <= pivot {"),
    Mutant(
        "one-length-fails", "a list of 4099 items is left as it is", "if items.len() > 1 {", "if items.len() > 1 && items.len() != 4099 {"
    ),
    Mutant("deep-calls", "the longer half goes to the call, so the stack can overflow", "if j - low < high - j {", "if j - low > high - j {"),
)


def broken(mutant: Mutant, source: str) -> str:
    if source.count(mutant.old) != 1:
        raise ValueError(f"{mutant.name}: the text to break occurs {source.count(mutant.old)} times")
    return source.replace(mutant.old, mutant.new)


def tests(source: str, folder: Path) -> str:
    """Builds the tests with `source` as the crate, and says which of them fail."""
    folder.mkdir()
    (folder / "lib.rs").write_text(source, encoding="utf-8")
    library, program = folder / "libkernels.rlib", folder / "tests.exe"
    common = ["rustc", "--edition", "2024", "-C", "debug-assertions=on"]
    subprocess.run([*common, "--crate-type", "rlib", "--crate-name", "kernels", "-o", library, folder / "lib.rs"], check=True)
    subprocess.run([*common, "--test", "--extern", f"kernels={library}", "-o", program, KERNELS / "tests" / "sort.rs"], check=True)
    try:
        done = subprocess.run([program], capture_output=True, text=True, timeout=TIME_LIMIT)
    except subprocess.TimeoutExpired:
        return "CAUGHT: never ends"
    failed = [line.split()[1] for line in done.stdout.splitlines() if line.startswith("test ") and line.endswith("FAILED")]
    if done.returncode == 0:
        return "MISSED: all tests pass"
    return f"CAUGHT: {len(failed)} tests fail" if failed else f"CAUGHT: the tests crash with {done.returncode:#x}"


def main() -> None:
    source = (KERNELS / "src" / "lib.rs").read_text(encoding="utf-8")
    if len(sys.argv) == 3 and sys.argv[1] == "--write":
        for mutant in MUTANTS:
            folder = Path(sys.argv[2]) / mutant.name
            folder.mkdir(parents=True, exist_ok=True)
            (folder / "lib.rs").write_text(broken(mutant, source), encoding="utf-8", newline="\n")
        return
    with tempfile.TemporaryDirectory() as temporary, ThreadPoolExecutor(5) as pool:
        root = Path(temporary)
        if not tests(source, root / "right").startswith("MISSED"):
            raise RuntimeError("the tests refuse the right code")
        results = pool.map(lambda m: tests(broken(m, source), root / m.name), MUTANTS)
        for mutant, result in zip(MUTANTS, results):
            print(f"{mutant.name:<18}{result:<34}{mutant.meaning}")


main()
