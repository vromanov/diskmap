"""Writes one copy of the layout for each deliberate bug."""
import shutil
import sys
from pathlib import Path

source, target = Path(sys.argv[1]), Path(sys.argv[2])
BUGS = {
    "share_overflows": ("if total < 1 << 96 {", "if total > 0 {"),
    "share_is_nothing": ("return (length as u128 * part / total) as u32;", "return 0;"),
    "cut_may_be_empty": ("let mut first = low + 1;", "let mut first = low;"),
    "cut_reaches_end": ("let mut last = high - 1;", "let mut last = high;"),
    "cut_not_in_middle": ("            first = middle + 1;", "            last = middle;"),
    "right_overlaps": ("x: area.x + width, y: area.y, width: area.width - width,", "x: area.x, y: area.y, width: area.width - width,"),
    "right_sticks_out": ("width: area.width - width, height: area.height }", "width: area.width, height: area.height }"),
    "gap_of_a_pixel": ("height: area.height - height }", "height: (area.height - height).saturating_sub(1) }"),
    "halves_swapped": ("""        place(sums, low, middle, left, out);
        place(sums, middle, high, right, out);""", """        place(sums, middle, high, right, out);
        place(sums, low, middle, left, out);"""),
    "find_edge": ("x - rect.x < rect.width", "x - rect.x <= rect.width"),
}
for name, (old, new) in BUGS.items():
    folder = target / name
    shutil.copytree(source, folder, dirs_exist_ok=True)
    code = folder / "src/lib.rt"
    text = code.read_text(encoding="utf-8")
    assert text.count(old) == 1, (name, text.count(old))
    code.write_text(text.replace(old, new), encoding="utf-8", newline="\n")
print(len(BUGS), "bugs")
