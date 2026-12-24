# Disk map

A Windows program that shows what fills a disk. Each folder is a rectangle, as large as what it holds. A left click opens a folder, and a right click, Backspace or Esc goes back. It only reads: it can't delete or change a file.

The same sources are built by two compilers, Rust and [Rattle](https://github.com/anthropics/rattle), to compare speed and memory.

```powershell
out\diskmap-rust.exe "C:\Program Files"      # without a folder, it opens C:\
out\diskmap-rattle.exe "C:\Program Files"
```

## What is shared

| Part | Rust | Rattle |
|---|---|---|
| `src/`: reading the disk, the tree, the window | the same files | the same files |
| Cutting the window into rectangles | `layout/src/lib.rs` | `rattle/layout/src/lib.rt`, with the same bodies |
| Calling Windows | `windows/src/lib.rs` | the crate `windows` of the Rattle port |

Both end the process on a panic, and need a processor with AVX2. In the shared files both check integer overflow and indices at run time.

The layout differs in that. Rust checks there too, but `lib.rt` is plain Rattle, which has no such checks because proofs replace them. So the times of `--layout` compare Rust with checks to Rattle without them.

## Build

| Version | Command | Needs |
|---|---|---|
| Rust | `cargo build --release`, then copy `target\release\diskmap.exe` to `out\diskmap-rust.exe` | Rust with the MSVC linker |
| Rattle | `wsl -d Ubuntu-24.04 -u root -- bash ../diskmap/rattle/build.sh` | WSL 2 and the kit of [rattle-windows](https://github.com/qubitpage/rattle-windows) |

Set `RATTLE_KIT` to the kit's folder. The kit used here has the SHA-256 `bc4b1a10dc8bf529768a8beedb5c72deb04bb012f43435c7094ba996c297a651`.

The Rattle port is unofficial, and its build checks no proof. `rattle/build.sh` runs its compiler with no network and no access to Windows drives.

## Compare

| Command | What it does |
|---|---|
| `py tools/bench.py 5` | runs both on the same work in turns, prints time and memory, and says so if their answers differ |
| `uv run --no-project --with pillow python tools/compare_windows.py` | opens both windows, does the same clicks, and compares the pictures pixel by pixel |

## Limits

- Sizes are lengths of files, not the space that they take on the disk. A compressed or sparse file takes less.
- A file with several hard links counts once for each.
- Links and junctions are shown with no size, and never followed.
- Folders that Windows doesn't let the user read count as empty. The window says how many there are.
