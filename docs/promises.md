# Promises of the disk map

A proof covers every input, and only what the promise says. The engine's promises are in the repository `rattle-gui`, `docs/engine.md`.

## Contracts

| Part | Promise | State |
|---|---|---|
| A disk-map frame takes no new memory after its buffers are allocated | `Picture` uses fixed-capacity lists, and the frame functions have `no_effects` and room preconditions | proved in `rattle/draw` and `rattle/map` |
| Tree of folders | a folder has the size of all that it holds, or the largest number if that is too much. No listing breaks the tree | proved in `rattle/disk` |
| Tree of folders | beside its size on the disk a folder has the bytes of content of its files: what its listing said, and after `roll_up` with those of all folders below. A file has none. The tree keeps one number for each folder, found by a search among the folders' numbers | proved in `rattle/disk` and `rattle/scan` |
| Names of one file | of the names of one file, the bytes and the content stay with the name that has the fewest folders above it, then comes first by path. Paths are compared name by name from the top, unit by unit through the volume's table of capitals, then by the units. Each other name takes nothing and has its own kind. No two files of the tree are one file | proved in `rattle/disk`. That this order is a total one is not proved |
| Names of one file, listed | on the ordinary way the first listed name of a file number has its bytes and content, in the order of the listings, and each later one takes nothing. The order of the nodes is that of the listings: fewest folders above first. One bit per number. A listing that doesn't fit in a full tree has marked its numbers all the same | proved in `rattle/scan` |
| Names of one file, listed | file numbers count only if the folder's resolved path starts with a drive letter, the drive is removable, fixed or a RAM disk, and the file system is named `NTFS` | proved in `rattle/translate`, of what Windows says |
| Sizes on the disk | the size of an entry of a listing is `AllocationSize`, and the folder's content is the sum of `EndOfFile` of its files | proved in `rattle/translate`. That Windows fills these fields is measured, not promised |
| Packed files | an entry's size is asked for by name only if the listing says 0 on the disk and more than 0 held, and it is no link, sparse file or file of a cloud | proved in `rattle/translate`. That such a file is one that Windows packed is measured. The call is in `rattle/disk_lent`, without a proof |
| Disk map | the header says what the opened folder takes on the disk, and what it holds only if the two read differently | proved in `rattle/map` |
| Disk map | at the root of a drive one tile, `Other used space`, stands for what the drive uses beyond the files, so the tiles stand for all that is in use. If the files take more than the drive uses, there is no such tile. Below a root there is none | proved for `arrange` and `draw` in `rattle/map`, and for `other_used` in `rattle/disk` |
| Disk map | at the root of a drive the header also says what is free. It says what is used only if the files take more than that. Without the drive's numbers it says neither | proved in `rattle/map` |
| Small map's file | it keeps the drive's used and free bytes, so the kept map has that tile too | proved in `rattle/kept` |
| Disk map | the hint of that tile names folders that could not be read only if the reading left some | proved in `rattle/map` |
| Tree of folders | a small tree can stand for a whole one: each node gets the size and the number of files that it has there, and each folder says how many items it holds without nodes, and their bytes. Nothing else of the tree changes | proved in `rattle/disk` |
| Tree of folders | the folder that is open in one tree is found in another by its names, folder by folder, and the nearest one above it stands for a folder that is gone | proved in `rattle/disk` |
| Small map | `keep` keeps the scanned folder and then each child of at least the given size, in the order of the whole tree, up to a given number of nodes. Each kept node has the kind, name, size and number of files that it has in the whole tree, under the same parent. Each folder says how many children are left out, and their bytes | proved in `rattle/kept` |
| Small map | a map is given for each scanned folder whose names have at most 255 units, with a limit of at most 16 million nodes. The steps are at most 3 for each node of the limit and one for each node of the whole tree | proved in `rattle/kept` |
| Small map's file | a map is read only from bytes that start with the mark and the version, have this volume's serial number and end in the sum of all bytes before it. Its time is the one in the header. What is written passes these checks | proved in `rattle/kept` |
| Small map's file | what is read is what was written, and no file that is cut off or has one changed byte gives a map | tested with `rattle/kept_check`: 2,000 random trees, each cut and each changed byte of a file of 3,100 bytes. Not proved |
| Small map's file | it lies in `Disk map/maps` below the person's local application data, so that only the person, the system and the administrators can read it. It is written beside the old one, sent to the disk and renamed over it. The serial number is that of the volume | tested with `store_probe` on real Windows, without rights. `rattle/store` has no promise |
| F5 | the tree that is shown while the disk is read anew is the coarse one of the kept map, at most 200,000 nodes, with the sizes of the whole one. The thread that reads makes it | proved for `coarse` in `rattle/kept`, and for `update` in `rattle/map` that it shows the coarse tree that came. That this one belongs to the whole tree is not proved |
| Freeing | the map frees no whole tree: each one that it has no more use for waits in a list, which the window takes and frees on a thread of its own | the list proved for `update` in `rattle/map`. That the window frees it elsewhere is measured, not proved |
| F5 | a reading starts only while none runs, by the chosen way. The map stays until the new one is done, and the open folder and the focus are the same after it, or the nearest folder above that the coarse tree has | proved for `Ways::on` in `rattle/rights` and `update` in `rattle/map`. That the edge obeys is tried with `hands`, not proved |
| Maps of the past | of one place only the last of a day, of a week after two weeks, of a month after two months stays. What stays takes at most 100 MB, the oldest go first | proved for `going` in `rattle/history` |
| Maps of the past | the one to compare with is the newest that is at least a day old, else the oldest | proved for `older` in `rattle/history` |
| Maps of the past | only a file that the program wrote is deleted: its name, its folder's name and its first 8 bytes | tested with `store_probe` on real Windows. `rattle/store` has no promise |
| Kept map in the window | it is read before the window opens and shown with the first picture. After a finished scan the new file is written on a thread of its own, and a window that is closed meanwhile waits for it | tested without rights: `helper_test --same` on a small folder on `D:`, `--keep` and `diskmap/src/keeping.rt`. A made drive has no volume number, so no map of it is kept. Not proved |
| Master file table | from the boot sector to one record and the reads of the whole table, each part gives what `rattle/ntfs/specs` says | proved in `rattle/ntfs` |
| Master file table | a file takes what all its data streams take, and record 8, the list of bad clusters, takes 0. A folder holds the sum of the lengths of its files' streams without a name | proved in `rattle/ntfs` |
| Master file table | what a file takes and holds goes into 8 bytes only if both come back as they were. A file of 2 GiB or more has its place in a list | the first is proved in `rattle/disk`. The list is in `rattle/diskmap/src/table.rt`, without a proof |
| Master file table | the tree is the listing from the root folder: each folder has exactly the shown names whose parent it is, and a folder comes once, so a circle in a damaged table ends | proved in `rattle/ntfs` |
| Disk map | each tile lies on the tile of its folder, no two of one level overlap, and a folder that can be opened shows all that it holds. No tile stands in the list that no folder added, not even one with no pixels | proved in `rattle/map` |
| Disk map | in the opened folder, items of 0 bytes share one strip apart from the tiles with bytes, at most one caption high and an eighth of the place, each the same share, or one tile with their count. The strip stands only once each item with bytes has its tile. Folders drawn inside have no strip | proved in `rattle/map`. That each tile is wide enough to see is not promised |
| Disk map | the mouse finds the innermost tile, a click opens its folder, and an event returns the area to redraw exactly when something changed | proved in `rattle/map` |
| Disk map | Tab and Shift+Tab move the focus through the tiles, with wrapping. Enter opens the focused folder | proved for `keyboard` in `rattle/map`. A theorem about a whole round of Tab is open |
| Disk map | a frame is the background, each tile once and in order, and the header with exactly the texts that the specification names, the switch and the note. Over a map nothing lies outside of the window, and each text is a valid part of the text buffer | proved in `rattle/map` |
| Disk map | the switch shows only where both ways can read and the window has room. A click or Enter on it reaches no tile. Tab goes through its halves and then through the tiles | proved in `rattle/map` |
| Disk map | a fast tree takes no map's place once a folder is opened there. A map stays while the other scan is waited for, and comes back if that one gives none, with the folder that was open: as it was, unless the window has another size. News of the other scan take no finished map away | proved in `rattle/map`. That `window.rt` sends the news in the right order is not proved |
| Disk map | the map from the last time gives way to each finished map, and never to how far a reading is. The finished map shows the folder that was open, or the nearest one above it that is still there. A folder that is open in the old map gives up no scan. Its header says when it was written and how much is read anew, below 100 and never less than before. Its folders show one tile for what was kept out | proved in `rattle/map` |
| Process with rights | its command line is `--hand-over`, 32 hex digits and a letter with a colon, or it is refused. The pipe's name is built from the digits alone | proved in `rattle/rights` |
| Process with rights | the window waits only for the process that it started, only while that one was heard less than 30 s ago, and not once it is closed. A map comes only of a whole tree. Every other end is the ordinary scan | proved in `rattle/rights` for each answer of `Watch::next`. That the edge asks it at least every 50 ms, and obeys it, is tried with `helper_test`, not proved |
| Two ways to scan | a map on the screen is the chosen way's, or the ordinary one's while the fast way has no answer yet. What is shown as progress is being read | proved in `rattle/rights` for `Ways::view` |
| Two ways to scan | the two never read at once, and each state has a map or a run that reads. A no or a failure never starts the ordinary scan again: it goes on. News of a stopped or replaced run changes nothing. Once a folder of the finished ordinary map is opened, no fast tree counts, and the switch says "ordinary" | proved in `rattle/rights` for `Ways::on`. That the window obeys the orders is not proved |
| Two ways to scan | a finished fast map waits while the folders are read for the other way. A turn back shows it, reads nothing and pauses the ordinary scan. Whichever scan ends while the other map is there, only one finished map is left | proved in `rattle/rights` for `Ways::on` and `Ways::current` |
| Two ways to scan | a switch only where both can read. The settings' number means the ordinary scan only if it is 1, else the fast one | proved in `rattle/rights` |
| Reading the disk | a disk that says stop is asked nothing more by the thread that heard it, and the scan gives no tree: so after the word at most the folders already asked for are listed, one for each thread | proved in `rattle/scan` |
| Reading the disk | several threads give the tree that one thread would: each folder is listed once, in order and by its own path, and the scan ends. This holds for any answers that the disk gives | proved in `rattle/scan` |
| Mark of a tile | the only fill of a frame that changes with the strength is the edge of the tile under the mouse, and it starts from the edge without the mouse. So at strength 0 the tiles look as without the mark | proved for `draw` in `rattle/map` |
| Tree through a pipe | a tree that is `sendable` arrives with the same nodes and names: the head, any progress messages and the sender's blocks, cut anywhere. `sendable` is a tree built by listings in the order of `take_folder`, with packed names and not summed up | proved in `rattle/handover` |
| Tree through a pipe | any bytes give the tree that `rattle/handover/specs` says, or its reason. The tree is built with `Tree::new`, `take_folder` and `add_children` only | proved in `rattle/handover` |
| Contrast on tiles | the caption of a tile of the disk map has at least 4.5 to the tile, in both themes: over all eight colours and the gray, at each strength that a tile can have | proved by `tiles` in `rattle/map/proofs/Colours.antt`, for the colours that `base_colour`, `folder_strength` and `file_strength` give. The strengths 25 and 45 of the small items and the gray stand there as numbers |
| Edge | a found file is the right entry, and a link is never followed | proved in `rattle/translate` |
| Edge | `C:` typed alone means the drive, not the folder that is current on it | proved for `is_bare_drive` in `rattle/translate`. That `long_path` uses it isn't proved: `helper_test` checks it |
| Edge | a drive's numbers are asked only for `X:\` of a removable, fixed or RAM drive. Used is all allocation units but the free ones, and free the free ones | proved for `is_drive_root` and `space_of` in `rattle/translate`. The call is in `rattle/disk_lent`, which has no promise: `helper_test` makes it for `C:` |
| Edge | one buffer of `FileFullDirectoryInfo` or `FileIdExtdDirectoryInfo` entries adds exactly its valid chain, in order, and accepts it when names have room. With file numbers each entry gets the number of its file: the low 48 bits of the file ID, or 0 for a folder, a link or a number over 32 bits. Without them each gets 0 | proved in `rattle/translate` |
| The whole check program | reading the made-up disk takes at most 41 steps, showing its map 986 and one use of each library 85 | proved in `rattle/whole`. Counted before the kept map: 36, 144 and 50 |
| Disk map | another folder comes with a zoom out of its own tile, also when the click or Enter was on a file in it. Back zooms into the tile of the folder that was left, and without one there is no zoom | proved for `update` and `keyboard` in `rattle/map` |
| Disk map's program | what each input changes, when a move is animated, what is drawn while the disk is read and after, and that the picture has room | proved in `rattle/map`, for `Browser` |
| Listing a folder | all entries of all buffers, in the order of the calls, each once, or an unread listing: never a part as the whole. An empty folder is read and has no entries. The loop doesn't panic. A folder that the listing with file numbers doesn't read is listed without them, so numbers never turn it into an unread or an empty one | proved in `rattle/listing`, if Windows keeps the contracts below. That `list` ends is proved only for a disk whose folders end, which Windows doesn't promise |
| Pipe to the process with rights | the pipe is made for this computer only, with one place, only if no other has its name, and only for reading. Its client can't let the server act in its name. The numbers and program names that trust is decided on are answers of named calls | proved in `rattle/pipe`, if Windows keeps the contracts below |
| Pipe to the process with rights | a read gives the bytes that the wait for it counted, from the start of a buffer of 1 MB, never more. No read starts while one goes on, and dropping the server cancels it and waits. A write that says yes wrote all. No handle stays open, and no panic | proved in `rattle/pipe`, if Windows keeps the contracts below |
| Reading a volume | a piece of the asked length, which is the reader's block at the asked offset's place after reads that each started where the one before ended, or a reason: the error of a call that failed, a read that gave too little or too much, or a piece out of range. No read asks for more than the block has room for, and no handle or event stays open. No panic | proved in `rattle/volume`, if Windows keeps the contracts below. That a function ends isn't proved, as no contract says that a call of Windows returns |

## Speed

A proof bounds the number of steps, and a measurement gives the time. Each part needs both.

| Part | Bound on the steps | State |
|---|---|---|
| Tree of folders | adding a listing takes two steps for each entry. All calls of `take_folder` together take one for each node. `roll_up` takes one for each node but the first, a path one for the node and one for each folder above, and the large children one for each child | proved in `rattle/disk`. The sort of the large children is a call of `std`, which no bound counts |
| Tiles of a folder | a folder of `c` entries takes at most `4 * (c + 1) + c * (2 + log2 (2 * (c + 1)))` steps, one item more than it has for the tile of what a kept map left out: all entries to sort out the large ones, then the layout and a tile for each size. A window takes 2 steps, one for each tile, and that bound for the shown folder and for each folder that is opened. The entries that are too small for a tile still count | proved in `rattle/map` for `fill` and `arrange`. Counted: a flat folder of 100,000 files takes 840,558 steps of 2,399,983 with equal sizes and 398,582 of 2,339,984 with doubling ones, so the bound is 3 to 6 times too large |
| Item under the mouse on the map | at most one step for each tile, and the number is exact: the steps and the place of the found tile add up to the number of tiles | proved in `rattle/map` for `tile_at` |
| Input of the disk map | once the tree is there, an input looks at the tiles at most once. Only another folder or window makes them anew, at the cost above. Going back also looks at the new tiles once, for the tile of the folder that was left | proved in `rattle/map` for `Browser`, against the ghost bounds of the trait `Program` |
| Frame of the disk map | `make_room` takes one step for each tile, and one for each folder on the two paths of the header. `draw` takes one for each tile and those of its caption, then those of the header | proved in `rattle/map` |
| Reading the disk | the calls of the disk are at most the folders of the tree, so each is listed once. The work of the scan itself is at most two steps for each node, four for each folder, the depth of each folder and two for each listed entry | proved in `rattle/scan`, and counted on all made-up disks of up to 6 nodes |
| Listing a folder | `add_listing` takes one step for each entry and each unit of its name: for any buffer at least 33 less than its length, as a chain whose names overlap is refused | proved in `rattle/translate` |
| Listing a folder | `list` takes what `create` takes and, for a folder with an end, for each of its buffers and the last call at most 8,160 steps, one of them for the call, and one step for the call that says the end. A call of Windows counts as nothing | proved in `rattle/listing` |
| Pipe to the process with rights | `write` takes at most one call for each byte and one more. Every other function makes a fixed number of calls | proved in `rattle/pipe`. A call of Windows counts as nothing |
| Reading a volume | at most one read for each byte from the piece's page to its end: at most the piece's length and 4,095 | proved in `rattle/volume`. A call of Windows counts as nothing |
| Master file table | a number takes one step for each byte, a run list at most its length and 16, a repair at most one for each 256 bytes, a record at most four for each byte, the reads at most one for each run and two for each record, the tree at most three for each part, two for each link, four for each usable name, one for each record and one for each folder that is read | proved in `rattle/ntfs` |
| Tree through a pipe | the receiver takes at most 4 steps for each byte and one for each node. The sender's steps are paid by the bytes of its blocks and the nodes that it passes. `sendable` takes at most 2 for each node | proved in `rattle/handover`. Measured on Linux, both sides together: 1 million nodes (58 MB of stream) take 90 to 110 ms, 22 million (1.28 GB) take 2.7 s |
| Reading the disk | each folder is listed once, and there are never more threads than folders in a round. A million folders of a made-up disk take 49 ms, and a chain of 1,000 folders 1.6 ms | that each is listed once is proved in `rattle/scan`, the rest is measured with `rattle/extremes`, on Linux |
| Frame | it handles only elements that changed, and with no change it does nothing | event area and fixed frame buffers proved in `rattle/map`; a 1,000-element frame measured at 5.6 ms |

## Memory

A scan takes 100 MB at a million: the tree, and the listings of one round (`check extremes rattle/extremes`).

Counting a file with several names once costs memory on the ordinary way: each entry carries the number of its file, and the scan keeps one bit for each number. On `C:/Windows` (numbers up to 22 million) the peak is 123.4 MB against 111.8 MB without the numbers, 10% more, and the time is 2% more (measured 2026-12-26, medians, 30 pairs of runs in turns). About 11 MB of the peak are the listings of one round. Smaller rounds give 6 MB of them back, but take 5 to 7% longer, so the rounds stay at 4,096. The set of numbers is reserved at the start, so it is never held twice while it grows.

The ordinary scan of a whole real `C:`, 19.7 million files, without rights, warm, one program after the other (measured 2026-12-26 at `b5023bb3a`, one run each). Windows said 3,690 GB used before and 3,699 GB after. 537 folders could not be read.

| | time | peak | near the end | sum of the files |
|---|---|---|---|---|
| before (`5bc3ff56f`) | 85.3 s | 2,017 MB | 1,506 MB | 4,498 GB, about 800 GB more than the disk uses |
| with sizes on the disk, each file once | 84.7 s | 2,022 MB | 1,510 MB | 3,637 GB on the disk, holds 3,672 GB: 53 to 62 GB less than the disk uses |

The window gives what a read freed back to Windows before it packs the kept map (`std::alloc::release_kept`). On `C:/Windows`, medians of 7 runs in turns (2026-12-26): peak 128.7 MB against 136.5 MB without the call and 120.5 MB of `5bc3ff56f`, and after the scan it holds 88 MB against 130 MB and 116 MB. The rest of the peak above `5bc3ff56f` is the file numbers, during the scan.

## What a whole program proves

A library that builds can still have a false contract, so only the verdict of a whole program that uses it can be relied on. `rattle/whole` is that program. It reads no real disk and prints nothing: `main` is total, and its exit status is the number of bytes of a made-up disk, which grows with the number of arguments. `check build rattle/whole` says `the whole crate is proved` (2026-12-25).

| Library | What the program's proof relies on | State |
|---|---|---|
| `rattle/disk` | `Tree::new`, `roll_up`, `node`, `len`, and through `scan` `add_children` and `take_folder` | in the program's verdict |
| `rattle/scan` | `scan`: each folder listed once, by its own path, with what that listing has | in the program's verdict |
| `rattle/map` | the program `Browser`: a new size, what was read, the finished tree, Escape at the root, a move outside of the window and a step of the animation. `make_room` and `view` of both stages | in the program's verdict, with `Map::draw` |
| `rattle/engine`, `rattle/draw` | `Driver::new`, `step`, `feed`, `frame` and `dpi_of`. `palette`, a new picture and its first command | in the program's verdict |
| `rattle/buffer`, `rattle/words` | through `draw_reading` and directly: the room of the lists, a number of one digit, and a size of 1536 bytes | in the program's verdict |
| `rattle/animation` | `new`, `update` for a tick and a user event, `view` | in the program's verdict |
| `rattle/layers` | `clicked` and `typed` with a modal window on top | in the program's verdict |
| `rattle/list` | `new`, `key`, `visible_rows`, `focus_into_view` | in the program's verdict |
| `rattle/measure` | `summary` of two measurements | in the program's verdict |
| `rattle/text` | `encode`, `Ends::of` and `fit` | in the program's verdict, without wrapping, selection and IME |
| `rattle/layout` | `tile` of one item, and `find` | in the program's verdict. `tile` says nothing of whether two items stand side by side or on top of each other |
| `rattle/pictures` | `new`, `compare`, `colours`, `bmp` | in the program's verdict |
| `rattle/tree` | `new`, `grow`, `add`, `get`, `remove` | in the program's verdict, after `add`, `grow` and `remove` got stronger contracts |
| `rattle/scene`, `rattle/window` | `add` of a panel and a button, Tab, Enter, a click, `draw` | in the program's verdict, after `add` and `draw` got stronger contracts |
| `rattle/field` | `new`, `insert`, `erase`, `draw` of a password, `take_text` | in the program's verdict |
| `rattle/app` | `new`, `add_window`, `add_field`, Enter, a click, `close_top` | in the program's verdict. The check refuses only a wrong target, and does not yet ask for the right one |
| `rattle/flow` | `arrange_into` of a row of two | in the program's verdict |

The program found contracts that were weaker for a caller than they read. All but the last are repaired:

- `Standing` and `Full` of `map` allowed any number of empty tiles, so no caller could show that a picture holds a map. Now no tile stands in the list that no folder added. `whole` shows that its tree gives at most five.
- The program `Browser` did not say that a move of the mouse or a new size keeps the tree, nor which tiles a finished read shows. It says both now.
- `App::update` accepted a body that does nothing for a click, a character and Backspace. Now it names the target.
- `tile` of `layout` says nothing of whether two items stand side by side or on top of each other. Open.

`lent`, `disk_lent`, `shell`, `rattle/translate` and the programs that call Windows have no part in the verdict. The program covers only the contracts that it needs, on the one disk that it makes up. A contract can't say that `main` calls a library: the verdict says that each use in the crate meets its contract. `Folders::tell` promises nothing, so the program says nothing about the numbers that are told while a disk is read.

## What Windows is trusted to do

`rattle/listing` declares the functions of Windows that list a folder, with a contract for each. A verdict of a program that uses it takes
these contracts as axioms and prints them. `rattle/listing_check` is such a program, on a made-up Windows written in C. The verdict is then
about that program on Linux, and it says what has to hold on Windows. One false axiom makes the whole verdict worthless.

| Function | A call has to have | Taken for granted afterwards | From |
|---|---|---|---|
| `CreateFileW` | a zero in the path. Only listing, shared, an existing folder, `FILE_FLAG_BACKUP_SEMANTICS` | only `Opened`: this name gave this handle | [CreateFileW](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew) |
| `GetFileInformationByHandleEx` | a handle that isn't `INVALID_HANDLE_VALUE`, class 14 or 19, at most the 16,384 bytes of a buffer that is aligned to 8 | a result other than 0: the buffer starts with a chain of entries that stay inside of it, each name ending before the next entry. `Answered`: this call gave this answer | [the function](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-getfileinformationbyhandleex), [FILE_FULL_DIR_INFO](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-file_full_dir_info), [FILE_ID_EXTD_DIR_INFO](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-file_id_extd_dir_info) |
| `GetLastError` | a call that failed directly before it | only `LastError`: this is what it gave | [GetLastError](https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-getlasterror) |
| `CloseHandle` | a handle that isn't `INVALID_HANDLE_VALUE` | only `Closed`: this handle was given to it | [CloseHandle](https://learn.microsoft.com/en-us/windows/win32/api/handleapi/nf-handleapi-closehandle) |
| `GetFinalPathNameByHandleW` | an open handle, at most 32,768 units | only `Resolved`: this handle gave this answer | [the function](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfinalpathnamebyhandlew) |
| `GetVolumeInformationByHandleW` | an open handle, only the file system's name, at most 16 units | only `Systemed` | [the function](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getvolumeinformationbyhandlew) |
| `GetDriveTypeW` | a zero-terminated root | only `Typed` | [the function](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getdrivetypew) |

- The documents don't say which error ends a folder. So 18 is no part of any contract: it is what the code takes for the end.
- "Directly before" is tracked by a last argument, `&mut Thread`, that Windows doesn't read. Every call takes it, so a proof forgets the
  failure mark after any call. In the x86-64 convention the caller makes and frees the room for arguments
  ([x64 calling convention](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention)).
- That a handle is open, and closed only once, comes from types: an open folder has no `Drop`, and `close` takes it.
- `Opened`, `Answered`, `LastError` and `Closed` are in `rattle/listing/specs/Sealed.antt`. Each is defined as true, so the axioms claim
  nothing more of Windows with them, and no contract becomes one that can't be met. They only name what a call gave. Since they are
  neither `abbrev` nor `unfoldable`, a proof outside of that module can't see that they are true: a made-up one was refused, with and
  without `unfolding`. So a function that passes a call on can't make its answer up. A change to that module can undo this, and the
  printed verdict names the relations without their definitions.
- `GetFileInformationByHandleEx` also gets the address of the folder's position, which it doesn't read either. So an answer stands for
  one call: asking twice and passing on the second answer is refused.

`out/listing_probe.exe` checks them on real Windows, on the calls that `list` makes, with class 19 and then with class 14. It only
reads. Build it with `coil exe rattle/listing_probe out/listing_probe.exe`. No test reads the drive `C:`, so a new run takes folders on `D:`:
`listing_probe EMPTY_FOLDER LONG_FOLDER A_FILE WALKED_FOLDER...`. Such a run on small folders kept every contract.

The numbers below are older than that rule. They were measured on 2026-12-26, Windows 10.0.26300, NTFS, no administrator, on
all of `C:/Windows` and `C:/Program Files`:

| Checked | Class 19, with file numbers | Class 14 |
|---|---|---|
| `GetFileInformationByHandleEx`, a result other than 0: the buffer starts with a chain whose names don't overlap | 195,315 of 195,315 calls | 195,156 of 195,156 calls |
| `GetFileInformationByHandleEx` writes nothing past the 16,384 bytes | 386,926 of 386,926 calls | 386,767 of 386,767 calls |
| Each opened folder is closed | 191,611 of 191,611 folders | 191,611 of 191,611 folders |
| A read listing has one entry of `ids` for each entry. Not part of the contract | 191,607 listings | 191,607 listings |
| A file's number is not 0. Not part of the contract | 470,910 of 470,910 files | no numbers |

- `CreateFileW` left the path as it was in 3,000 of 3,000 calls, `CloseHandle` gave a result other than 0 in 2,000 of 2,000, and
  the process had 78 handles before and after.
- A call that failed on an open folder left error 18 in 191,610 cases and 87 once, for the path that was a file.
- In that run, a big folder, an empty one and a path of 674 units were read. A folder without rights, a missing one, a file and a network path that
  doesn't exist were unread.
- `listing_probe --ids FOLDER` says which class reads a folder, and prints each entry's sizes and file number. On a folder with a
  file in its record, a compressed, a sparse, a packed and a hard-linked file, the numbers are those of `fsutil file queryfileid`,
  and both names of the link have one. Through `\\localhost\C$` the same numbers came.
- A 9P folder (`\\wsl.localhost`) refuses class 19 and is read with class 14. Microsoft's page of `FILE_ID_EXTD_DIR_INFO` names no
  client Windows that supports class 19, but Windows 10.0.26300 answered it on NTFS. So a volume that refuses it falls back.
- So the listing is proved, if these functions keep these contracts, and they kept them in these calls.
- Not checked: a network folder of another computer, FAT and exFAT, a folder that changes while it is listed, and what
  `GetLastError` and `CloseHandle` leave untouched.

What these promises don't cover:

- `Opened`, `LastError` and `Closed` say that a call gave this, not that no other call was made beside it.
- That the listing takes the only memory, and that the 16 KB buffer is on the stack, is read from the code.

### Reading a volume

`rattle/volume` declares seven functions of Windows in `src/kernel.rt`. An `ensures` of them only names what a call answered, with a relation
of `specs/Sealed.antt` that is defined as true. `rattle/volume_check` is a program on a made-up Windows written in C, and its verdict prints
the seven axioms. The verdict of a library alone isn't enough: `rattle/volume` passed with a `&mut Vec` in two of these calls, and the
program's verdict refused both.

| Function | A call has to have | From |
|---|---|---|
| `CreateFileW` | a zero in the name. Only reading, shared, an existing file or volume, overlapped, with or without `FILE_FLAG_NO_BUFFERING` | [CreateFileW](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew) |
| `CreateEventW` | no name, reset by hand, not set | [CreateEventW](https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-createeventw) |
| `ReadFile` | an open handle, no count, and `bytes` inside the block from the index `at` on | [ReadFile](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-readfile) |
| `GetOverlappedResult` | an open handle, and it waits | [GetOverlappedResult](https://learn.microsoft.com/en-us/windows/win32/api/ioapiset/nf-ioapiset-getoverlappedresult) |
| `GetLastError` | a call that failed directly before it | [GetLastError](https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-getlasterror) |
| `CloseHandle` | not `INVALID_HANDLE_VALUE` | [CloseHandle](https://learn.microsoft.com/en-us/windows/win32/api/handleapi/nf-handleapi-closehandle) |
| `GetVolumeInformationW` | a zero in the root, only the file system's name, room for at most 16 units | [GetVolumeInformationW](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getvolumeinformationw) |

Taken for granted with them, and not written as a clause: `ReadFile` writes at most `bytes` bytes from `place` on, nothing writes into the
block once the wait has returned, and `GetVolumeInformationW` writes at most `size` units.

`out/volume_probe.exe FOLDER` checks them on real Windows, with a file of 3 MB and 777 bytes in place of a volume. Build it with
`coil exe rattle/volume_probe out/volume_probe.exe`. Measured on 2026-12-26, Windows 10.0.26300, NTFS, no administrator, each line through the file cache and
past it:

| Checked | Kept in |
|---|---|
| A piece has the bytes that the standard library reads there | 120 of 120 pieces |
| The same through one reader, again and again | 400 of 400 pieces |
| The same with 16 threads through one handle | 16 of 16 threads |
| `ReadFile` writes the file's bytes, and only where it is told. Past the cache each of these reads was pending | 15 of 15 reads |
| Nothing changes in the buffer after the wait has returned, for 2 ms | 15 of 15 reads |
| A piece at the end, over it or far past it gives a reason | 3 of 3 |
| As many handles after 1,000 opens and reads as before | 87 and 87 |
| `GetVolumeInformationW` writes no unit past the size | 5 of 5 sizes |

What these promises don't cover:

- That `place` is the block's start moved by `at`. It is two lines of `read_once`, read and not proved: the logic ties no address to a `Vec`.
- That the memory is aligned to 4,096 bytes for a read past the cache, for the same reason. The stand-in fails such a read, and the probe
  reads so.
- Which bytes the volume holds, and that a later read leaves those of an earlier one where they are.
- That a call of Windows returns, so no function with a call is proved to end.
- That one handle serves several threads at once. The probe tries it.
- Which error Windows gives. Past the file cache, a piece that runs over the end gives 87 (`ERROR_INVALID_PARAMETER`), not 38.
- A real volume: the probe asks for no rights. Nor a disk with sectors of 4,096 bytes.

### The pipe and the process

`rattle/pipe` declares twenty functions of Windows in `src/kernel.rt`, in the same way as `rattle/volume`. `rattle/pipe_check` runs both
ends of a pipe on a made-up Windows written in C, and its verdict prints the twenty axioms.

| Function | A call has to have |
|---|---|
| [`CreateNamedPipeW`](https://learn.microsoft.com/en-us/windows/win32/api/namedpipeapi/nf-namedpipeapi-createnamedpipew) | a zero in the name. Inbound, first instance, overlapped, no remote clients, one instance, the default security |
| [`ConnectNamedPipe`](https://learn.microsoft.com/en-us/windows/win32/api/namedpipeapi/nf-namedpipeapi-connectnamedpipe) | an open handle, and no operation going on |
| [`ReadFile`](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-readfile) | an open handle, no operation going on, and `bytes` inside the buffer |
| [`GetOverlappedResult`](https://learn.microsoft.com/en-us/windows/win32/api/ioapiset/nf-ioapiset-getoverlappedresult) | an open handle, and it waits |
| [`CancelIoEx`](https://learn.microsoft.com/en-us/windows/win32/fileio/cancelioex-func) | an open handle. It only asks: the wait after it says that the operation has ended |
| [`CreateFileW`](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew) | a zero in the name. Only writing, `SECURITY_SQOS_PRESENT` with `SECURITY_IDENTIFICATION` |
| [`WriteFile`](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-writefile) | an open handle, no `OVERLAPPED`, and `bytes` inside the list |
| [`GetNamedPipeClientProcessId`](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-getnamedpipeclientprocessid), [`...ServerProcessId`](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-getnamedpipeserverprocessid) | an open handle |
| [`OpenProcess`](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-openprocess) | only `PROCESS_QUERY_LIMITED_INFORMATION` |
| [`QueryFullProcessImageNameW`](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-queryfullprocessimagenamew) | the Win32 form, and no more room than the list has |
| [`ShellExecuteExW`](https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-shellexecuteexw) | 112 bytes, its mask, hidden, no folder, and a zero in each of the three texts |
| [`GetProcessId`](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getprocessid), [`GetExitCodeProcess`](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getexitcodeprocess) | an open handle |
| [`WaitForSingleObject`](https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-waitforsingleobject) | an open handle |
| [`CreateEventW`](https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-createeventw) | no name, reset by hand, not set |
| [`CloseHandle`](https://learn.microsoft.com/en-us/windows/win32/api/handleapi/nf-handleapi-closehandle) | a handle that is neither 0 nor `INVALID_HANDLE_VALUE` |
| [`GetLastError`](https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-getlasterror) | a call that failed directly before it |
| [`CoInitializeEx`](https://learn.microsoft.com/en-us/windows/win32/api/combaseapi/nf-combaseapi-coinitializeex) | no reserved value |
| [`BCryptGenRandom`](https://learn.microsoft.com/en-us/windows/win32/api/bcrypt/nf-bcrypt-bcryptgenrandom) | the system's source, and no more bytes than the array has |

Taken for granted with them, and not written as a clause: `ReadFile` writes at most `bytes` bytes, nothing writes into the buffer once the
wait has returned, and `ShellExecuteExW` and `QueryFullProcessImageNameW` write inside what they get.

Who is trusted rests on these answers. `rights` decides on them, and the contracts of `rattle/pipe` say where each comes from:

| Decision | Number or name | The answer of Windows |
|---|---|---|
| The window takes a client: `rights::trusts_client` | `Server::client` | `GetNamedPipeClientProcessId` for the pipe |
| | `Process::id` | `GetProcessId` for the handle that `ShellExecuteExW` gave |
| The process with rights writes: `rights::trusts_server` | `Client::server_image` | `GetNamedPipeServerProcessId`, `OpenProcess` for that number, `QueryFullProcessImageNameW` for that handle |
| | `own_image` | `QueryFullProcessImageNameW` for this process |

The client's check says that the server runs the same program. It doesn't say that this server started it: a second copy of the disk map
that made the same name would pass. No argument of the disk map names a pipe for it to make, so another program can't ask for that.

`out/pipe_probe.exe FOLDER` checks the calls on real Windows. It starts copies of itself with the verb `open`. Build it with
`coil exe rattle/pipe_probe out/pipe_probe.exe`. Measured on 2026-12-26, Windows 10.0.26300, no administrator:

| Checked | Kept in |
|---|---|
| A second pipe of the name, a second client and the name through `\\localhost` are refused | errors 231, 231 and 5 |
| The client's number is that of this process, and of a started process as `GetProcessId` says it | 2 of 2 |
| A copy of the program under another name sees another program at the server's end | 1 of 1 |
| A read gives the next bytes that were written, and no others, of 40 million | 40 of 40 pieces |
| Two reads of 200 ms with nothing to read | 416 ms |
| `ReadFile` writes the pipe's bytes, and only where it is told | 6 of 6 reads |
| After a cancel and a wait, a write changes nothing in the buffer | 100 of 100 |
| As many handles after 1,000 rounds of pipes, and after 20 starts and 20 failed ones | 302 and 302 |

What these promises don't cover:

- That the address that `ReadFile` and `WriteFile` get is the buffer's, moved by the index: two lines, read and not proved.
- That the `OVERLAPPED` stays at its address while an operation goes on. It is in a `Box`, which is read, not proved.
- Which bytes a write sends: that the other end reads them is the probe's, not a contract's.
- That a call of Windows returns, so no function with a call is proved to end. A `write` to a pipe that nobody reads waits.
- That a process number isn't given to another process between `GetNamedPipeServerProcessId` and `OpenProcess`.
- What the started process does, and `runas`: the probe and the tests start with `open`.

### Calls without a contract

`rattle/disk_lent` calls five functions of Windows with no contract: `GetDriveTypeW`, `GetDiskSpaceInformationW`,
`GetCompressedFileSizeW`, `RegGetValueW` and `RegSetKeyValueW`. The window's calls are in `rattle-gui`.

## A made drive for tests

No test has to read a real drive to know what a scan must find. `rattle/made` is a drive that is a pure function of a seed:
the folders, their files with names, kinds and sizes, and the totals of the whole. It holds nothing, so 20 million files
take as little memory as 20. It has files with two names, links, packed and empty files, names in Cyrillic and outside of
the first 65536 characters, names that differ only in case, a folder of up to 100,000 files, a chain of 200 folders and a
folder that can't be read.

Proved: the folders in a folder are exactly those whose parent it is, the files of the folders follow each other with no
gap, and the stated totals are the sums over all listings.

Two more libraries let the program read it, each with its own code for what Windows says:

| Library | What it gives | Proved |
|---|---|---|
| `rattle/made_disk` | the buffers that `GetFileInformationByHandleEx` fills, for listing folder by folder | each call ends, gets on, and gives a chain of entries or an error |
| `rattle/made_volume` | the bytes of an NTFS volume with its table of files, a record at a time | each read ends and stays inside its records |

That the buffers and the bytes say what the drive has, no promise says. This finds such a fault:

    out/diskmap-rattle.exe --made-check SEED FILES [FOLDERS]

It reads the made drive both ways, with the program's own listing, translation and table reader, and compares each tree with
the drive's totals. It ends with 1 if they differ. The table shows the locked folder too, so its totals are those of
`Drive::unlocked`. Measured on 2026-12-26, with two other programs on the computer: 20,000,000 files, 1.2 s folder by folder
and 1.4 s by the table, both the same to the byte.

The window opens a made drive with `--made SEED FILES [FOLDERS]`, or with `--made-table` to read it by the table, such as
`--made 1 100000`. It keeps no map, opens no volume, and says that a fifth of the drive is free. Without `FOLDERS` there is
one folder for each 100 files.
