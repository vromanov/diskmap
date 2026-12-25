# The GUI engine: parts and promises

The engine is written in Rattle, and the disk map is its first program. A proof can cover the parts that only compute. It can't cover Windows or the graphics driver, so those stay behind a thin edge.

```
Windows events -> focus and clicks -> tree of elements -> layout -> list of drawing commands -> renderer
                  \_____________________ proved ______________________________________/   \_ measured _/
```

The proved part is made of pure functions. `update(state, event)` gives the next state, and `view(state)` gives the drawing commands. They read no clock and no file, and change nothing that they weren't given. The state is passed on and not copied, so this costs no time and no memory. `rattle/patterns` has a small example.

| Step | Part | State |
|---|---|---|
| 1 | Layout: cuts a window into rectangles | proved, 25 of 25 deliberate bugs are refused |
| 2 | Tree of elements with handles that go stale safely | `rattle/tree` keeps the elements, `rattle/scene` the window as a list with depths |
| 3 | Events, focus, modal windows, password field | `rattle/window` puts them together: `update(event)` and `draw`. `rattle/layers` and `rattle/field` stand alone so far |
| 4 | Window and renderer, the disk map on top of the engine | the disk map runs on the proved libraries, with GDI. Its pictures equal those of the old one |
| 5 | Joined app: text fields, modal windows and event routing | proved in `rattle/app`, 12 of 12 deliberate bugs are refused |

What comes after that, with what each step has to give, is in [todo.md](todo.md).

## Promises

| Part | Promise | State |
|---|---|---|
| Layout | rectangles stay in the window, none overlap, and they leave no gap | proved |
| Layout | they keep the items' order, and each cut gives space by weight | proved |
| Layout | the item under the mouse is the right one | proved |
| General layout | direct children keep their order, stay inside the container, and do not overlap | proved for `place_children` and `arrange_into` in `rattle/flow`, with `TreeApart` and `TreeInside` for every parent |
| General layout | each child gets its minimum or its weighted share | proved for `place_children` and `arrange_into` in `rattle/flow` |
| General layout | a placement that is too small carries its needed and available sizes | proved for `with_overflow`, `mark_overflows` and `arrange_into` in `rattle/flow` |
| General layout | a flat tree is laid out in fixed passes without recursion | proved for `arrange_into` in `rattle/flow` |
| Text | UTF-16 encoding keeps every scalar and uses a pair above `0xFFFF` | proved for `encode` in `rattle/text` |
| Text | fitting returns the whole text or a prefix ending in one ellipsis | proved for `fit` and `whole` in `rattle/text` |
| Text | line breaks lose no character, repeat none, and keep every line within its place | proved for `wrap` in `rattle/text`, with `WrapProperties` |
| Text | mouse and key selection stay inside the text, and the clipboard returns the selected range | proved for `select_at`, `select_key` and `clipboard` in `rattle/text` |
| Text | IME insertion keeps every UTF-16 surrogate pair together | proved for `ime_insert` in `rattle/text` |
| Long lists | scrolling clamps the position, also after the list gets shorter | proved for `max_offset`, `scroll_to` and `shorten` in `rattle/list` |
| Long lists | visible rows are limited by the window | proved for `visible_rows` in `rattle/list` |
| Long lists | wheel, keys, the bar and focus keep the position valid and show the focused row | proved for `wheel`, `key`, `bar` and `focus_into_view` in `rattle/list` |
| Fixed frame buffers | a list has a fixed allocation, and push, clear and slices take no new memory | proved for `FrameList` in `rattle/buffer`, and used by `rattle/map` |
| A disk-map frame takes no new memory after its buffers are allocated | `Picture` uses fixed-capacity lists, and the frame functions have `no_effects` and room preconditions | proved in `rattle/map` |
| Tree | a handle to a removed element gives "gone", never another element | proved in `rattle/tree` |
| Focus | it is only on an element that exists, is enabled, and is visible with all that is around it | proved in `rattle/scene` |
| Focus | Tab goes to the nearest active element after this one, or to the first one after the last | proved in `rattle/scene` |
| Window | a click presses the active element on top at the point, Tab moves on, Enter presses what has the focus | proved in `rattle/window` |
| Window | an event says "draw again" exactly when something changed | proved in `rattle/window` |
| Animation | a user event finishes the current animation, and reduced motion finishes it at once | proved for `update` in `rattle/animation`, and measured for the Windows hover fade in `rattle/diskmap` |
| Picture | it has each element that one can see once, in order, and no other | proved in `rattle/scene` |
| Modal window | no click and no key reaches what is under it, and a click gets lost only because of it | proved in `rattle/layers` |
| Joined app | a click places the caret in the field under the mouse, and keys go to the field with the focus | proved in `rattle/app` |
| Joined app | a modal window gets the key instead of the window beneath it, and closing it restores the focus | proved in `rattle/app` |
| Joined app | an event goes to exactly one element, or to none | proved in `rattle/app` |
| Tree of folders | a folder has the size of all that it holds, or the largest number if that is too much. No listing breaks the tree | proved in `rattle/disk` |
| Disk map | each tile lies on the tile of its folder, no two of one level overlap, and a folder that can be opened shows all that it holds | proved in `rattle/map` |
| Disk map | the mouse finds the innermost tile, a click opens its folder, and an event returns the area to redraw exactly when something changed | proved in `rattle/map` |
| Disk map | Tab and Shift+Tab move the focus through the tiles, with wrapping. Enter opens the focused folder | measured in the Windows edge, not proved |
| Disk map | a frame is the background, each tile once and in order, and the header with exactly the texts that the specification names. Nothing lies outside of the window, and each text is a valid part of the text buffer | proved in `rattle/map` |
| Reading the disk | several threads give the tree that one thread would: each folder is listed once, in order and by its own path, and the scan ends. This holds for any answers that the disk gives | proved in `rattle/scan` |
| Theme | dark and light palettes, contrast colours, and the system accent | proved in `rattle/translate` |
| Edge | a message of Windows is the right event, a found file the right entry, and a link is never followed | proved in `rattle/translate` |
| Edge | one `FileFullDirectoryInfo` buffer adds exactly its valid chain, in order, and accepts it when names have room | proved in `rattle/translate` |
| Listing a folder | all entries of all buffers, in the order of the calls, each once, or an unread listing: never a part as the whole. An empty folder is read and has no entries. The loop doesn't panic | proved in `rattle/listing`, if Windows keeps the contracts below. That `list` ends is proved only for a disk whose folders end, which Windows doesn't promise |
| Edge | `WM_DPICHANGED` gives the new DPI from the low word of `wparam` | proved in `rattle/translate` |
| Edge | what Windows lends is given back: a handle, a font, a bitmap, the right to paint | the compiler refuses a program that forgets it, by the types in `rattle/lent` |
| Texts | the digits of a number read as that number, and a size is rounded down and has the right unit | proved in `rattle/words` |
| Password field | what is drawn depends only on the length of the text | proved in `rattle/field` |

## Speed

A proof bounds the number of steps, and a measurement gives the time. Each part needs both.

| Part | Bound on the steps | State |
|---|---|---|
| Finding a place in a sorted list | `2 ^ looks <= 2 * items + 1`, so 20 looks for a million items | proved in `rattle/search` |
| Layout of `n` items | each cut has `2 ^ looks <= 2 * n`. The whole layout has one cut fewer than the items | proved in `rattle/layout` |
| Small layouts | fixed waiting arrays avoid clearing the longest list | measured with `out/bench.exe`: new/old frame ratio 101% |
| General layout | fixed passes over `n` nodes, with no recursion | proved loops in `rattle/flow`, measured with `rattle/extremes`: about 7 ms for a million nodes |
| Text | one pass over `n` scalars, with copies of the result | measured with `rattle/extremes`: about 0.56 ms for encoding, 0.06 ms for fitting, 0.50 ms for wrapping and 0.22 ms for IME insertion at a million scalars |
| Long lists | visible rows take time only for the rows in the window | measured with `rattle/extremes`: a fixed 10-row window stays at about 0.09 µs while the list grows to a million rows, and a growing window takes about 0.56 ms |
| Item under the mouse | it goes down the tree of cuts, so it takes only the depth. For 100,000 points and 20 items: 725 µs before, 43 µs now | proved to be the right item |
| Depth of the tree of cuts | `2 ^ depth <= 2 * items * (2 * total + 1) ^ 2` for every input. It was 10,000 for 9,999 empty items and one of 1 byte, which overflowed the stack of the Rust version. Now a loop with at most 323 waiting halves does the work, and a million such items take 14 ms | proved in `rattle/layout` |
| Window with 1,000 elements | Tab 0.9 µs, click 0.8 µs, list of drawing commands 1.6 µs. With 100,000 elements 4, 57 and 116 µs | measured with `rattle/window_bench`, on Linux |
| App events | a click over `n` elements and a key, Backspace, Tab or Enter over `n` windows | measured with `rattle/extremes`, on Linux |
| Tree | finding, adding and removing by handle take a fixed number of steps | no loops, and `check promises rattle/tree` reports `once` for each operation |
| Reading the disk | each folder is listed once, and there are never more threads than folders in a round. A million folders of a made-up disk take 49 ms, and a chain of 1,000 folders 1.6 ms | that each is listed once is proved in `rattle/scan`, the rest is measured with `rattle/extremes`, on Linux |
| Frame | it handles only elements that changed, and with no change it does nothing | event area and fixed frame buffers proved in `rattle/map`; a 1,000-element frame measured at 5.6 ms |

## Memory

| Promise | How | State |
|---|---|---|
| Finding the element under the mouse takes no memory | `limited_to no_effects` | proved |
| A frame takes no new memory | the caller owns the buffers, and the frame's functions have `no_effects` | proved for the layout (`tile_into`), Tab, clicks and drawing a field |
| A fixed frame buffer takes no new memory after construction | `FrameList` allocates `capacity` places once. `push`, `extend`, `clear` and `as_slice` have `no_effects` | proved in `rattle/buffer` |
| Text added to a fixed buffer takes no new memory | `push_ascii`, `push_number` and `push_size` in `rattle/words` have `no_effects` and room preconditions | proved in `rattle/words` |
| Memory grows only when an element is added | the tree reuses the places of removed elements. After 4 billion removals a place is given up, so that no old handle works again | proved in `rattle/tree` |

`check extremes rattle/extremes` measures it too. At a million scalars, the text cases take 4.2 MB for encoding, 3.9 MB for fitting, 24.1 MB for wrapping and 11.7 MB for IME insertion. A scan takes 100 MB: the tree, and the listings of one round. A new layout takes 31 MB: 32 bytes for each item, as its contract says. A BMP file takes 4 bytes for each pixel.

`no_effects` also bans panics, system calls and threads. It can't bound the stack, so the depth of the tree gets its own limit.

## Renderer

The engine gives a list of drawing commands, and a renderer draws it. So the proved part doesn't know what draws.

| Renderer | Uses | When |
|---|---|---|
| GDI | the processor | first: the disk map has it already, and pictures can be compared pixel by pixel |
| Direct3D 11 | the graphics card | second: for animation, large windows and effects |

Calls to a renderer are calls to foreign code. Their contracts are assumptions, and nothing proves the driver. A fresh bench measured GDI at 5.5 ms against the 6.9 ms budget. Direct3D is not required yet. The two-renderer comparison has not been run.

## What Windows is trusted to do

`rattle/listing` declares the functions of Windows that list a folder, with a contract for each. A verdict of a program that uses it takes
these contracts as axioms and prints them. `rattle/listing_check` is such a program, on a made-up Windows written in C. The verdict is then
about that program on Linux, and it says what has to hold on Windows. One false axiom makes the whole verdict worthless.

| Function | A call has to have | Taken for granted afterwards | From |
|---|---|---|---|
| `CreateFileW` | a zero in the path. Only listing, shared, an existing folder, `FILE_FLAG_BACKUP_SEMANTICS` | only `Opened`: this name gave this handle | [CreateFileW](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew) |
| `GetFileInformationByHandleEx` | a handle that isn't `INVALID_HANDLE_VALUE`, class 14, at most the 16,384 bytes of a buffer that is aligned to 8 | a result other than 0: the buffer starts with a chain of entries that stay inside of it. `Answered`: this call gave this answer | [the function](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-getfileinformationbyhandleex), [FILE_FULL_DIR_INFO](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-file_full_dir_info) |
| `GetLastError` | a call that failed directly before it | only `LastError`: this is what it gave | [GetLastError](https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-getlasterror) |
| `CloseHandle` | a handle that isn't `INVALID_HANDLE_VALUE` | only `Closed`: this handle was given to it | [CloseHandle](https://learn.microsoft.com/en-us/windows/win32/api/handleapi/nf-handleapi-closehandle) |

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

`out/listing_probe.exe` checks them on real Windows, on the calls that `list` makes. It only reads. Build it with
`rattle/build.sh listing_probe`. Measured on 2026-12-25, Windows 10.0.26300, NTFS, no administrator, all of `C:/Windows` and
`C:/Program Files`:

| Checked | Kept in |
|---|---|
| `CreateFileW` leaves the path as it was | 3,000 of 3,000 calls |
| `GetFileInformationByHandleEx`, a result other than 0: the buffer starts with a chain | 195,207 of 195,207 calls |
| `GetFileInformationByHandleEx` writes nothing past the 16,384 bytes | 386,869 of 386,869 calls |
| `CloseHandle` gives a result other than 0. Not part of the contract | 2,000 of 2,000 calls |
| Each opened folder is closed, and the process has as many handles after as before | 191,662 of 191,662 folders, 71 handles |

- A call that failed on an open folder left error 18 in 191,661 cases and 87 once, for the path that was a file.
- A big folder, an empty one and a path of 574 units were read. A folder without rights, a missing one, a file and a network path that
  doesn't exist were unread.
- So the listing is proved, if these functions keep these contracts, and they kept them in these calls.
- Not checked: a network folder that exists, other file systems than NTFS, a folder that changes while it is listed, and what
  `GetLastError` and `CloseHandle` leave untouched.

What these promises don't cover:

- `Opened`, `LastError` and `Closed` say that a call gave this, not that no other call was made beside it.
- That the listing takes the only memory, and that the 16 KB buffer is on the stack, is read from the code.

## What the proof says about the Windows program

The official verdicts use `x86_64-linux`. The port can compile the same MIR for Windows. No theorem covers `diskmap-rattle.exe` or its runtime.

| Question | Answer |
|---|---|
| Can the exe get a verdict of its own? | No. It needs a proved model of Windows, a runtime and a linker, and the port has none of the three |
| What is the best that one can say? | "The functions are the proved ones. The runtime, the linker and Windows are trusted." For `rattle/search` and a layout probe, both compiled targets matched the usual output on the tested inputs. [proof-to-exe.md](proof-to-exe.md) records 64 equal layout triples and a repeated search comparison on 2026-12-25 |
| Would the same proofs hold for Windows? | The official `verdict --mir` and the port `compile` produced Windows and Linux programs from the same MIR. This is not a verdict for the Windows runtime. The disk map was not tried |

So the engine keeps everything that decides in the proved libraries. The part that calls Windows stays thin and is tested by comparing pictures.
