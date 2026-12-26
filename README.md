# Disk map

See what fills a disk: each folder and file is a rectangle, as large as the room that it takes.

![The disk map of a folder: videos, games, photos, downloads and projects as nested rectangles with their sizes](docs/images/map.png)

It is a Windows program, written in [Rattle](https://github.com/anthropics/rattle), a Rust-like language whose
**promises** a build proves. It only reads your files: no command deletes or changes one.

## What you can do with it

| You want to | Do this |
|---|---|
| find what takes the most room in a folder or a drive | `diskmap.exe FOLDER` |
| look into a folder, and come back | click it. Right click, Backspace or Esc goes back |
| see what a clean-up freed | press F5: the map stays while the disk is read again |
| read a large NTFS drive faster | open its root and allow the request for administrator rights |
| see the last map at once | start the program again on the same folder or drive |
| get the totals as text, for a script | `diskmap.exe --scan FOLDER` |
| look into an image of an NTFS volume | `diskmap.exe --table IMAGE` |
| try it without reading your disk | `diskmap.exe --made 1 100000` |

## Get started

You need:

- Windows 11, 64-bit,
- memory for the files that you scan: a drive with 20 million files took about 2 GB, and 4 GB by the fast way.

### From a release

There is no release yet. A release will be one file, `diskmap-X.Y.Z-windows-x64.zip`, with its checksum in
`SHA256SUMS`. Unpack it and start `diskmap.exe` with a folder.

The program is not signed. At the first start of a downloaded copy, Windows SmartScreen shows **Windows protected
your PC**, with an unknown publisher. Before you go on, check that the file is the released one:

```
Get-FileHash .\diskmap-X.Y.Z-windows-x64.zip -Algorithm SHA256
```

The 64 characters under `Hash` have to be those in the line of `SHA256SUMS` with the same file name. Upper and
lower case don't matter. If they match, choose **More info**, then **Run anyway**. If they don't, delete the file.

### From source

You also need Git and `coil` with its toolchain, from [rattle-coil](https://github.com/vromanov/rattle-coil).
**`coil` has no release yet**, and building it takes a copy of `coil.exe`, so today only people who have one can
go on.

The program uses three other repositories. Clone all four into one folder:

```
git clone https://github.com/vromanov/rattle-base
git clone https://github.com/vromanov/rattle-gui
git clone https://github.com/vromanov/gui-hands
git clone https://github.com/vromanov/diskmap
cd diskmap
coil exe crates/diskmap out/diskmap.exe
.\out\diskmap.exe ..
```

`coil exe` ends with `out/diskmap.exe: built in` and the seconds. The last command opens the map of the folder that
holds the four clones.

Start it with a folder. Without one it opens `C:\`, and at the root of a drive Windows asks for administrator
rights. You can say no: the program then reads folder by folder.

## How to use it

### In the window

| Action | Mouse | Keyboard |
|---|---|---|
| open a folder | click a tile | Tab or Shift+Tab to mark it, then Enter |
| go back | right click | Backspace or Esc |
| read the disk again | | F5 |
| choose the fast or the ordinary reading, at the root of an NTFS drive | click the switch in the header | Tab to it, then Enter |

The header shows the folder, its size and its number of files. Under the pointer it shows the size and the path.

- **Grey strip:** files that take nothing on the disk, such as empty ones. If there are too many to point at, they
  are one tile such as `3,000 items   0 B`.
- **Other used space:** at the root of a drive, what Windows counts as used and the reading didn't find, such as
  folders that you can't read.
- A file with several names (hard links) counts once. Its other names take 0 bytes.

### On the command line

The program is a window program, so PowerShell shows nothing of what it prints unless you pipe it: add `| Out-Host`.
PowerShell then also waits for it, and sets `$LASTEXITCODE`.

| Command | What it does |
|---|---|
| `diskmap.exe [FOLDER]` | opens the map of a folder or a drive, `C:\` without one |
| `diskmap.exe --scan FOLDER [CUTS]` | prints totals and times, without a window. It reads on 2^CUTS threads: 3 by default, at most 6 |
| `diskmap.exe --table PATH` | prints the totals of an NTFS volume or image, read from its master file table. A volume needs administrator rights |
| `diskmap.exe --ask C:` | asks Windows for the rights, reads the volume in a process of its own, and prints what came of it |
| `diskmap.exe --made SEED FILES [FOLDERS]` | opens the map of a made drive, which exists in memory only |
| `diskmap.exe --made-table SEED FILES [FOLDERS]` | the same, read by the made drive's file table |
| `diskmap.exe --made-check SEED FILES [FOLDERS]` | reads a made drive both ways and compares both with its totals |

`made:SEED:FILES` in place of a folder names a made drive too. There is no `--help`: the program takes any other word
as a folder. (`--hand-over` is how the window starts its process with rights. It is not for you.)

```
> .\out\diskmap.exe --scan .. | Out-Host
folders 582
files 927
bytes 974224576
holds 444995740
unreadable 0
scan_us 34122
sum_us 22
```

`bytes` is the room taken on the disk, `holds` the length of the files' content, `unreadable` the folders that
couldn't be listed, and the times are in microseconds. At the root of a drive it also prints `used`, `free` and
`other`.

```
> .\out\diskmap.exe --made-check 1 100000 | Out-Host
stated : 99951 files, 1001 folders, 39571816448 bytes, 1 unreadable
in all : 100000 files, 1001 folders, 39575212032 bytes, 0 unreadable
listed : 99951 files, 1001 folders, 39571816448 bytes, 1 unreadable, in 17 ms: as stated
by table: 100000 files, 1001 folders, 39575212032 bytes, 0 unreadable, in 10 ms: as stated
```

It ends with 0 if both readings are as stated, and with 1 if not.

## What it writes, and where

It writes nothing into the folders that it reads. It keeps these, and sends them nowhere:

| What | Where | Size |
|---|---|---|
| the map of the last reading, to show it at once next time | `%LOCALAPPDATA%\Disk map\maps` | about 8 MB for a full drive with 21 million files |
| smaller maps of earlier days, to tell later what grew. No view shows them yet | `%LOCALAPPDATA%\Disk map\history` | at most 100 MB together |
| your choice of the fast or the ordinary reading | the value `Scan` in `HKEY_CURRENT_USER\Software\Disk map` | |

The maps hold names and sizes of your folders and files. Delete the folders to delete them. Nothing else is lost.

## What is proved, and what isn't

A promise stands in the source above a function, and the build proves it for every input. This one is a part of the
promise of `list` in [`listing`](crates/listing/src/lib.rt), which reads one folder:

```
ensures unread {
    result.0.is_read ≡ false → (result.0.entries ≡ []) × (result.0.names ≡ []) × ...
```

It says: if the folder could not be read whole, the answer has no entries and no names. So the map never shows a
part of a folder as if it were all of it. The proof takes for granted that Windows' functions keep the contracts
that the source states for them. `listing_probe` tries these contracts on real Windows.

Proved, in their libraries: the tree of folders and its sums, the reading on several threads, the layout of the
tiles, clicks and keys, what the answers of Windows mean, the bytes of the kept map, the reading of the NTFS file
table and the pipe to the process with rights. [docs/promises.md](docs/promises.md) lists each promise.

Not proved:

- the program around the libraries (`crates/diskmap`), `disk_lent` and `store`, which call Windows and promise
  nothing,
- `diskmap.exe` itself: it comes from the same source, but no proof covers that compiler step,
- Windows, and what its functions do.

## Limits

- Tried on Windows 11 on one desktop computer only, at a display scale of 100%.
- The fast reading works on NTFS volumes only, and needs administrator rights. The answer "no" to Windows' question
  has never been tried on a real computer.
- On a network share, and on a file system other than NTFS, each name of a file counts, and the header says so.
- Links and junctions are shown with no size, and never followed.
- The size of a file that Windows compressed itself (`compact /exe`) is asked for file by file, which is slow where
  there are many. On a network share such a file counts as nothing.
- `--scan` of a folder that doesn't exist prints zeros and `unreadable 1`, and ends with 0.
- If the program runs out of memory, or meets an error of its own, it ends and the window is gone.
- It can't delete files.

## Build from source and test

```
coil exe crates/diskmap out/diskmap.exe    # the program
coil all crates                            # the proof and the planted bugs of each library
```

`coil all` also builds three check programs, in which C code stands in for Windows. For them it needs GCC for Windows,
MinGW-w64, tried with WinLibs GCC 13.2.0. Put `gcc.exe` on your `PATH`, or its path into the variable `COIL_GCC`.
Without it these three get no answer, with `no gcc.exe`, and the run fails.

[CONTRIBUTING.md](CONTRIBUTING.md) says how to run the tests on real Windows. How the reading works:
[docs/design/reading-a-disk.md](docs/design/reading-a-disk.md).

## Help, contributing, license

- Questions, bugs and ideas: open an issue. Maintained by [@vromanov](https://github.com/vromanov).
- [CONTRIBUTING.md](CONTRIBUTING.md), [code of conduct](CODE_OF_CONDUCT.md), [security](SECURITY.md).
- [Apache License 2.0](LICENSE).

## The other repositories

- [rattle-coil](https://github.com/vromanov/rattle-coil): `coil`, which proves and builds Rattle code on Windows.
- [rattle-base](https://github.com/vromanov/rattle-base): proved libraries for any program.
- [rattle-gui](https://github.com/vromanov/rattle-gui): an engine for windows with proved parts.
- [gui-hands](https://github.com/vromanov/gui-hands): works a window without a person, for tests.
- [rattle-windows](https://github.com/vromanov/rattle-windows): the Rattle prover and compiler for Windows.
- [langbench](https://github.com/vromanov/langbench): the same tasks in several languages, timed.
