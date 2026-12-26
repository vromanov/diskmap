# Disk map

A Windows program that shows what fills a disk. Each folder is a rectangle, as large as what it holds. A left click opens a folder, and a right click, Backspace or Esc goes back. F5 reads the disk again: the map stays, with the same folder open and the same focus, until the new one is done. It only reads: it can't delete or change a file of yours. It writes two things of its own: your choice between the fast and the ordinary scan, the value `Scan` below `HKEY_CURRENT_USER\Software\Disk map`, and [the kept map and the maps of the past](#the-kept-map-and-the-maps-of-the-past).

It is written in [Rattle](https://github.com/anthropics/rattle), a language whose promises are proved.

```powershell
out\diskmap-rattle.exe "C:\Program Files"             # without a folder, it opens C:\
out\diskmap-rattle.exe D:                             # the drive D:\
out\diskmap-rattle.exe --scan "C:\Program Files"      # prints totals and times
```

## Example without a disk

The program can make a drive in memory and read it both ways, with no disk and no window:

```
> diskmap-rattle.exe --made-check 1 100000
stated : 99951 files, 1001 folders, 39571816448 bytes, 1 unreadable
in all : 100000 files, 1001 folders, 39575212032 bytes, 0 unreadable
listed : 99951 files, 1001 folders, 39571816448 bytes, 1 unreadable, in 15 ms: as stated
by table: 100000 files, 1001 folders, 39575212032 bytes, 0 unreadable, in 10 ms: as stated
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

## Limits

- A size is what Windows says the file takes on the disk. The header adds what the opened folder holds if that reads differently, such as `41.9 MB on the disk, holds 99.1 MB`.
- Files that take nothing on the disk, such as empty or wholly sparse ones, share one grey strip in the opened folder. If too many share it to point at each, it is one tile such as `3,000 items   0 B`. The folders drawn inside have no strip: open a folder to see them.
- Without the fast scan, the size of a file that Windows compressed itself (`compact /exe`) is asked for one by one, on a local NTFS volume only. On a network share such a file is counted as taking nothing.
- At the root of a drive, one more tile, `Other used space`, stands for what Windows counts as used and the reading didn't find: folders that you can't read, and what Windows keeps for itself. The header says what is free. Windows is asked right after the reading, so on a busy disk the numbers are those of that moment.
- A file with several hard links counts once. The name with the fewest folders above it has its size, and among those the first by name. A further name has no size, so it stands in the grey strip. The header says that its content is counted at another name, and doesn't say which.
- On a network share, and on a file system other than NTFS, each name of a file counts. The header says so.
- Links and junctions are shown with no size, and never followed.
- Folders that Windows doesn't let the user read count as empty. The window says how many there are.

## What is proved

The tree of folders, the reading on several threads, the tiles, clicks and keys, what Windows' answers mean, the bytes of the kept map,
the file table of NTFS and the pipe to the process with rights. The calls to Windows are trusted: their contracts are printed with the
verdict. `rattle/diskmap`, `rattle/disk_lent` and `rattle/store` promise nothing. No theorem covers the `.exe` or Windows.
Each promise: [docs/promises.md](docs/promises.md).

## Who uses what

It uses `rattle-base`, `rattle-gui` and `gui-hands`, through `rattle/crates.paths`. Nothing uses it. The older version in Rust,
for comparison, is in the repository `langbench`.

## Commands

```
coil all rattle                                    # the verdict and the planted bugs of every library
coil exe rattle/diskmap out/diskmap-rattle.exe     # the program
```

`coil` reads `rattle/crates.paths` from its next version. Until then both commands stop at the first crate of another
repository, with `declares no library`.

How to build, prove and stay fast: see the repository `coil`.
