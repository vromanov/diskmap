"""Writes one copy of bisect for each deliberate bug."""
import shutil
import sys
from pathlib import Path

source, target = Path(sys.argv[1]), Path(sys.argv[2])
BUGS = {
    "strict-test": ("if items[middle] < key {", "if items[middle] <= key {"),
    "skips-one": ("high = middle;", "high = middle - 1;"),
    "never-ends": ("low = middle + 1;", "low = middle;"),
    "reads-past-end": ("let mut high = items.len();", "let mut high = items.len() + 1;"),
    "sorted-off-by-one": ("while i < items.len() {", "while i + 1 < items.len() {"),
    "main-wrong-code": ('println!("{key} is at index {at}");\n        0', 'println!("{key} is at index {at}");\n        1'),
    "main-wrong-text": ('println!("{key} is at index {at}");', 'println!("{key} is at index {}", at / 2);'),
}
for name, (old, new) in BUGS.items():
    folder = target / name.replace("-", "_")
    shutil.copytree(source, folder, dirs_exist_ok=True)
    main = folder / "src/main.rt"
    text = main.read_text(encoding="utf-8")
    assert text.count(old) == 1, name
    main.write_text(text.replace(old, new), encoding="utf-8", newline="\n")
    print(name)
