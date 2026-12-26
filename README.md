# Disk map

A Windows program that shows what fills a disk. Each folder is a rectangle, as large as what it holds. A left click opens a folder, and a right click, Backspace or Esc goes back. F5 reads the disk again: the map stays, with the same folder open and the same focus, until the new one is done. It only reads: it can't delete or change a file of yours. It writes two things of its own: your choice between the fast and the ordinary scan, the value `Scan` below `HKEY_CURRENT_USER\Software\Disk map`, and [the kept map and the maps of the past](#the-kept-map-and-the-maps-of-the-past).

It is written in [Rattle](https://github.com/anthropics/rattle), a language whose promises are proved. An older version in Rust is kept to compare with.

```powershell
out\diskmap-rattle.exe "C:\Program Files"             # without a folder, it opens C:\
out\diskmap-rattle.exe D:                             # the drive D:\
out\diskmap-rattle.exe --scan "C:\Program Files"      # prints totals and times
```

## The kept map and the maps of the past

At the next start the program shows the map of the last time at once, while it reads the disk anew. The header says when that map was made and how much is read. The new map takes its place when it is done, with the same folder open.

- **Where:** `%LOCALAPPDATA%\Disk map\maps`, one file for each folder or drive that you scanned.
- **What is in it:** names and sizes of your folders and files, and the used and free space of a drive. Only what is large enough to be seen is kept: about 8 MB for a full disk of 21 million files.
- **Who can read it:** you, Windows itself and administrators. The program sends it nowhere.
- **To delete it:** delete the folder. The next start then shows the reading of the disk, as the first one did.

The program also saves a coarser map of each scan in `%LOCALAPPDATA%\Disk map\history`, to tell later what has grown.

- **What is in it:** the same kind of names and sizes, only of larger items. A full drive of 3.6 TB takes about 1.6 MB.
- **How many:** the last one of each day for two weeks, then one a week up to two months, then one a month. A year is about 33 maps of one drive.
- **The limit:** 100 MB for all folders and drives together. The oldest go first.
- **To delete them:** delete the folder. Nothing else is lost. The program deletes only files that it wrote there, and never sends them anywhere.

```powershell
Remove-Item -Recurse "$env:LOCALAPPDATA\Disk map\maps"
```

## How it is built

| Part | Where | Proved |
|---|---|---|
| Reading the disk on 8 threads, and the tree of folders | `rattle/scan`, `rattle/disk` | yes |
| The disk map's program: tiles, clicks, keys and what is drawn | `rattle/map`, `rattle/layout`, `rattle/words` | yes |
| The loop of every program: inputs, driver, drawing commands and themes | `rattle/engine`, `rattle/draw`, `rattle/animation` | yes |
| What a folder's listing of Windows means | `rattle/translate` | yes |
| The small map that is kept, and the bytes of its file | `rattle/kept` | yes. That what is read is what was written is tested, not proved |
| The kept map's file on this computer | `rattle/store` | no. `rattle/store_probe` checks it on real Windows |
| The window of every program | `rattle/shell` | no. It decides nothing |
| Listing a folder, reading a volume, and the pipe to the process with rights | `rattle/listing`, `rattle/volume`, `rattle/pipe` | yes, if Windows keeps the contracts that the verdict prints |
| Every other function of Windows for a window | `rattle/lent` | no. A handle, a font or a bitmap that is not given back doesn't compile |
| Windows' functions for drives, files and the disk map's setting | `rattle/disk_lent` | no. It decides nothing |
| The start of the program, and reading the disk | `rattle/diskmap` | no |
| The older version in Rust, not updated any more | `src`, `layout`, `windows` | no |

## Build

| Version | Command | Needs |
|---|---|---|
| Rust | from this folder, `cargo build --release`, then copy `target\release\diskmap.exe` to `out\diskmap-rust.exe` | Rust with the MSVC linker |
| Rattle | `coil exe rattle/diskmap out/diskmap-rattle.exe` | Coil, our driver for the compiler on Windows, after its `coil prepare`. No WSL |
| `out\compare.exe` and `out\bench.exe`, which compare two versions | `coil exe rattle/compare out/compare.exe`, the same with `bench` | the same |

`coil exe` takes each program's libraries from its `BUILD.bazel`. `WINDOWS.bazel` beside it names what only the Windows program needs: libraries and programs without proofs, and the DLLs of `extern` blocks.

The compiler is built for Windows from the sources of [rattle-windows](https://github.com/qubitpage/rattle-windows), commit `31a6c67`. SHA-256 of its `rattle.exe`: `c18a3abc772163d5f8b3ebb4b6b346b25a76ac61ffe535230d851c4b59cfa2b8`. No release has it yet.

The Rattle port is unofficial, and its build checks no proof. `coil exe` runs its compiler in a Windows container that sees copies of the sources, not the project.

## Proofs

| Crate | What is proved | Deliberate bugs that are refused |
|---|---|---|
| `rattle/layout` | the rectangles fill the window with no gap and no overlap, in the items' order and by their weight. It takes no memory, and each cut takes about log2 of the items in steps. The item under the mouse is found by going down the cuts, and no input makes them deep | 25 of 25 |
| `rattle/tree` | the store of a window's elements: an old handle never finds another element, and a freed place is used again. `add` refuses only with no free place, and `remove` gives back the element of the handle | 14 of 14 |
| `rattle/scene` | where Tab goes, which element one sees at a point, and that the picture has exactly the elements that one sees, in order. `add` refuses only a node that no element could hold | 20 of 20 |
| `rattle/window` | what a click, Tab and Enter do. The focus is always on something that one can press. With nothing changed there is nothing to draw. A drawing fits its buffer and has each element once | 14 of 14 |
| `rattle/layers` | no click and no key reaches a window beneath a modal one | 10 of 10 |
| `rattle/field` | what is drawn for a password depends only on its length. Editing at a caret, with a limit, can be undone exactly. A click goes to the nearest border between two characters | 22 of 22 |
| `rattle/pictures` | whether two pictures are the same, and the smallest box around the pixels that differ. The number of colours, and each byte of a BMP file | 15 of 15 |
| `rattle/disk` | the tree of folders. Each folder has the size of all that it holds, a listing that doesn't fit changes nothing, and the large children come in one fixed order | 60 of 60 |
| `rattle/map` | the disk map's tiles, events and drawing. No two tiles of one level overlap and none is missing, a click opens the folder under the mouse, nothing is drawn again without a change, and nothing outside of the window. No tile stands in the list that no folder added | 163 of 163 |
| `rattle/history` | which maps of the past go: all but the last of a day, a week or a month, and then the oldest, until the rest takes at most 100 MB. Which older map a new one is compared with | 14 of 14 |
| `rattle/scan` | reading the disk on several threads without a lock. Each folder is listed once and by its own path, and the tree is that of a single thread. The numbers in the window while it reads add up what each folder holds, and after each round they are exactly those of the tree | 43 of 43 |
| `rattle/translate` | which entry a found file is. Links are never followed | 45 of 45 |
| `rattle/app` | windows on top of each other with text fields. A click and typing name the field that they are for, and change only it | 17 of 17 |
| `rattle/text` | UTF-16, cutting and wrapping by the real end of each letter, the caret, the selection and IME input | 22 of 22 |
| `rattle/draw` | the drawing commands, the colours of the theme and the fonts, and what the theme setting of Windows means | 31 of 31 |
| `rattle/engine` | one loop for every program: each input reaches it once and in order, and the window gets one set of orders | 57 of 57 |
| `rattle/words` | numbers and sizes as text. The digits read as the number, and a size is rounded down and has the right unit | 15 of 15 |
| `rattle/measure` | the least, the middle and the largest of several measurements | 7 of 7 |
| `rattle/bisect` | the search finds the right place in a sorted list | 5 of 5 in the search, 0 of 2 in `main`, which promises nothing |
| `rattle/search` | the same, and how many items it looks at | |
| `rattle/whole` | a whole program over the libraries: `main` is total, and its exit status is the number of bytes of a made-up disk that it reads with `scan` and sums with `disk`. Then it shows the tree with `map`. The status grows with the number of arguments | 20 of 20 |
| `rattle/patterns` | one small example for each kind of promise: undo, saving and loading, a list with a limit, a pure state and its view | 12 of 12 |

In a Bazel workspace with the Rattle rules, `bazel run //CRATE:NAME.dev` lists the open goals, and `bazel build //CRATE:NAME` gives the verdict. A crate's `bugs.toml` has its deliberate bugs. The verdicts come from the official compiler, built from its sources. They are about the Linux build, so they don't cover `diskmap-rattle.exe`, which the port's compiler makes.

The disk map is the first program of a GUI engine. [Its parts and promises](docs/engine.md) say what is proved and what is planned.

## Compare

| Command | What it does |
|---|---|
| `out\bench.exe out\diskmap-rattle-reference.exe out\diskmap-rattle.exe FOLDER 9` | runs both on the same work in turns, 9 times each, and prints the time and the memory of reading and of a frame. It ends with 0 if both gave the same answers, 1 if they differ, 2 if it could not measure |
| `out\compare.exe out\diskmap-rust.exe out\diskmap-rattle.exe FOLDER` | opens both programs on the folder, does the same clicks in each, and compares six pictures pixel by pixel. It saves them as BMP files in `out\`, and ends with 0 if all are the same, 1 if some differ, 2 if it could not compare |

## Compare the languages alone

Most of the disk map's time is Windows' own. `langbench` has seven tasks that need no files and no window: `hash`, `collatz`, `sort`, `table`, `trees`, `matrix` and `locks`. Their algorithms are in `langbench/kernels/src/lib.rs`, which both languages build. Only `locks` uses the standard library.

| Version | Indices checked | Overflow checked | Memory allocator |
|---|---|---|---|
| `rust-usual`, Rust's default | yes | no | the system's |
| `rust-mimalloc` | yes | no | mimalloc, which Rattle's is designed after |
| `rust-checked` | yes | yes | the system's |
| `rattle-checked`, the Rust dialect | yes | yes | Rattle's |
| `rattle-unchecked`, plain Rattle | no | no | Rattle's |

Plain Rattle needs no checks because its proofs replace them. This build proves nothing yet, so for now its speed comes without that guarantee.

| Build | Command, from this folder |
|---|---|
| Rattle, for Windows and Linux | `wsl -d Ubuntu-24.04 -u root -- bash ../diskmap/rattle/build.sh`, the one build that still needs WSL |
| Rust, for Windows | `cargo build --profile usual -p langbench`, the same with `--features mimalloc`, and `cargo build --release -p langbench`. Copy each to `out\langbench\rust-NAME.exe` |
| Rust, for Linux | `bash langbench/build_linux.sh` |

This comparison is finished and not updated any more. The script that ran all versions in turns is in the history of git, before 2026-12-25.

## Limits

- A size is what Windows says the file takes on the disk. The header adds what the opened folder holds if that reads differently, such as `41.9 MB on the disk, holds 99.1 MB`.
- Files that take nothing on the disk, such as empty or wholly sparse ones, share one grey strip in the opened folder. If too many share it to point at each, it is one tile such as `3,000 items   0 B`. The folders drawn inside have no strip: open a folder to see them.
- Without the fast scan, the size of a file that Windows compressed itself (`compact /exe`) is asked for one by one, on a local NTFS volume only. On a network share such a file is counted as taking nothing.
- At the root of a drive, one more tile, `Other used space`, stands for what Windows counts as used and the reading didn't find: folders that you can't read, and what Windows keeps for itself. The header says what is free. Windows is asked right after the reading, so on a busy disk the numbers are those of that moment.
- A file with several hard links counts once. The name with the fewest folders above it has its size, and among those the first by name. A further name has no size, so it stands in the grey strip. The header says that its content is counted at another name, and doesn't say which.
- On a network share, and on a file system other than NTFS, each name of a file counts. The header says so.
- Links and junctions are shown with no size, and never followed.
- Folders that Windows doesn't let the user read count as empty. The window says how many there are.
