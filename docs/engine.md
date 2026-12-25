# The GUI engine: parts and promises

The engine is written in Rattle, and the disk map is its first program. A proof can cover the parts that only compute. It can't cover Windows or the graphics driver, so those stay behind a thin edge.

```
Windows events -> focus and clicks -> tree of elements -> layout -> list of drawing commands -> renderer
                  \_____________________ proved ______________________________________/   \_ measured _/
```

The proved part is made of pure functions. `update(state, input)` changes the state, and `view(state)` gives the drawing commands. They read no clock and no file, and change nothing that they weren't given. The state is passed on and not copied, so this costs no time and no memory. `rattle/patterns` has a small example.

Every program runs in one loop. It gives the trait `Program` of `rattle/engine`: `update`, `make_room` and `view`. The pure `Driver` of the same
library carries the animation and the theme. `rattle/shell` is the window: it turns messages into inputs, draws commands, and sets timers as the
driver says. `rattle/draw` holds the commands. The disk map's program is `rattle/map`, and `rattle/diskmap` only starts it. The engine imports
nothing of the disk map.

| Step | Part | State |
|---|---|---|
| 1 | Layout: cuts a window into rectangles | proved, 25 of 25 deliberate bugs are refused |
| 2 | Tree of elements with handles that go stale safely | `rattle/tree` keeps the elements, `rattle/scene` the window as a list with depths |
| 3 | Events, focus, modal windows, password field | `rattle/window` puts them together: `update(event)` and `draw`. `rattle/layers` and `rattle/field` stand alone so far |
| 4 | Window and renderer, the disk map on top of the engine | the disk map runs on the proved libraries, with GDI. Its pictures equal those of the old one |
| 5 | Joined app: text fields, modal windows and event routing | proved in `rattle/app`, 17 of 17 deliberate bugs are refused |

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
| Text | the edge measures where each UTF-16 unit of a text ends. A list of the wrong length, or one that falls, is refused. A surrogate pair is one letter | proved for `Ends::of` in `rattle/text`, for any rising numbers. `lent::Ruler` asks Windows for them, with no proof |
| Text | a text that fits stays whole. Else it is the longest beginning that fits with an ellipsis, or nothing if the ellipsis alone does not fit | proved for `fit` and `whole` in `rattle/text` |
| Text | line breaks lose no letter and repeat none. Each line fits its place, unless it is one letter that is wider. A line ends behind its last space, if it has one | proved for `wrap` in `rattle/text`, with `WrapProperties` |
| Text | a click puts the caret at the nearest border between two letters. From a border back to its caret is the same caret, if no letter has the width 0 | proved for `Ends::caret_at` and `Ends::place` in `rattle/text` |
| Text | mouse and key selection stay inside the text, and the clipboard returns the selected range | proved for `select_at`, `select_key` and `clipboard` in `rattle/text` |
| Text | IME insertion keeps every UTF-16 surrogate pair together | proved for `ime_insert` in `rattle/text` |
| Long lists | scrolling clamps the position, also after the list gets shorter | proved for `max_offset`, `scroll_to` and `shorten` in `rattle/list` |
| Long lists | visible rows are limited by the window | proved for `visible_rows` in `rattle/list` |
| Long lists | wheel, keys, the bar and focus keep the position valid and show the focused row | proved for `wheel`, `key`, `bar` and `focus_into_view` in `rattle/list` |
| Fixed frame buffers | a list has a fixed allocation, and push, clear and slices take no new memory | proved for `FrameList` in `rattle/buffer`, and used by `rattle/draw` |
| A disk-map frame takes no new memory after its buffers are allocated | `Picture` uses fixed-capacity lists, and the frame functions have `no_effects` and room preconditions | proved in `rattle/draw` and `rattle/map` |
| Tree | a handle to a removed element gives "gone", never another element | proved in `rattle/tree` |
| Focus | it is only on an element that exists, is enabled, and is visible with all that is around it | proved in `rattle/scene` |
| Focus | Tab goes to the nearest active element after this one, or to the first one after the last | proved in `rattle/scene` |
| Window | a click presses the active element on top at the point, Tab moves on, Enter presses what has the focus | proved in `rattle/window` |
| Window | an event says "draw again" exactly when something changed | proved in `rattle/window` |
| Animation | a user event finishes the current animation, and reduced motion finishes it at once | proved for `update` in `rattle/animation`, and for every program in `rattle/engine` |
| Picture | it has each element that one can see once, in order, and no other | proved in `rattle/scene` |
| Modal window | no click and no key reaches what is under it, and a click gets lost only because of it | proved in `rattle/layers` |
| Joined app | a click in a field puts the caret at the border nearest to it, by the letter ends that the edge measured. Ends that are not one for each character leave the caret. Keys go to the field with the focus | proved in `rattle/app` |
| Joined app | a modal window gets the key instead of the window beneath it, and closing it restores the focus | proved in `rattle/app` |
| Joined app | an event goes to exactly one element, or to none | proved in `rattle/app` |
| Joined app | a click on an active element names it, and a character or Backspace names the field with the focus. That field is still there afterwards. Without a target nothing changes | proved in `rattle/app` |
| Tree of folders | a folder has the size of all that it holds, or the largest number if that is too much. No listing breaks the tree | proved in `rattle/disk` |
| Disk map | each tile lies on the tile of its folder, no two of one level overlap, and a folder that can be opened shows all that it holds. No tile stands in the list that no folder added, not even one with no pixels | proved in `rattle/map` |
| Disk map | the mouse finds the innermost tile, a click opens its folder, and an event returns the area to redraw exactly when something changed | proved in `rattle/map` |
| Disk map | Tab and Shift+Tab move the focus through the tiles, with wrapping. Enter opens the focused folder | proved for `keyboard` in `rattle/map`. A theorem about a whole round of Tab is open |
| Disk map | a frame is the background, each tile once and in order, and the header with exactly the texts that the specification names. Nothing lies outside of the window, and each text is a valid part of the text buffer | proved in `rattle/map` |
| Reading the disk | several threads give the tree that one thread would: each folder is listed once, in order and by its own path, and the scan ends. This holds for any answers that the disk gives | proved in `rattle/scan` |
| Theme | dark and light palettes, contrast colours, and the system accent | proved in `rattle/draw` |
| Edge | a found file is the right entry, and a link is never followed | proved in `rattle/translate` |
| Picture of commands | room grows and never shrinks, and a picture that is large enough stays as it is. A text of a command is a part of the texts | proved in `rattle/draw` |
| Colours | a fill that fades comes out of the background with the animation, and all others keep the theme's colour | proved for `fill_colour` in `rattle/draw` |
| Driver | each input reaches the program exactly once, and a list of inputs in its order | proved for `step` and `feed` in `rattle/engine`, for any program |
| Driver | the timer of the animation runs exactly while an animation is active | proved in `rattle/engine` |
| Driver | nothing is drawn again without a change, and the area that the program names is drawn again. If only the animation or the theme changed, the whole window is | proved in `rattle/engine` |
| Driver | a user's input ends a running animation, and less motion ends it at once | proved in `rattle/engine` |
| Messages | a message of Windows is the right input | proved for `input_of` and `class_of` in `rattle/engine` |
| Disk map's program | what each input changes, when a move is animated, what is drawn while the disk is read and after, and that the picture has room | proved in `rattle/map`, for `Browser` |
| Edge | `WM_DPICHANGED` gives the new DPI from the low word of `wparam` | proved for `dpi_of` in `rattle/engine` |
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
| Text | one pass over `n` scalars, with copies of the result | measured with `rattle/extremes`: at a million letters, about 1 to 3 ms for encoding, 1 ms for the letter ends, 0.3 ms for fitting or for a click, 5 to 6 ms for wrapping and 1.5 ms for IME insertion, on a loaded machine |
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

`check extremes rattle/extremes` measures it too. At a million scalars, the text cases take 4.2 MB for encoding, 3.9 MB for the letter ends, 3.9 MB for fitting, 23.8 MB for wrapping and 11.7 MB for IME insertion. A scan takes 100 MB: the tree, and the listings of one round. A new layout takes 31 MB: 32 bytes for each item, as its contract says. A BMP file takes 4 bytes for each pixel.

`no_effects` also bans panics, system calls and threads. It can't bound the stack, so the depth of the tree gets its own limit.

## Renderer

The engine gives a list of drawing commands, and a renderer draws it. So the proved part doesn't know what draws.

| Renderer | Uses | When |
|---|---|---|
| GDI | the processor | first: the disk map has it already, and pictures can be compared pixel by pixel |
| Direct3D 11 | the graphics card | second: for animation, large windows and effects |

Calls to a renderer are calls to foreign code. Their contracts are assumptions, and nothing proves the driver. A fresh bench measured GDI at 5.5 ms against the 6.9 ms budget. Direct3D is not required yet. The two-renderer comparison has not been run.

## What the proof says about the Windows program

The official verdicts use `x86_64-linux`. The port can compile the same MIR for Windows. No theorem covers `diskmap-rattle.exe` or its runtime.

| Question | Answer |
|---|---|
| Can the exe get a verdict of its own? | No. It needs a proved model of Windows, a runtime and a linker, and the port has none of the three |
| What is the best that one can say? | "The functions are the proved ones. The runtime, the linker and Windows are trusted." For `rattle/search` and a layout probe, both compiled targets matched the usual output on the tested inputs. [proof-to-exe.md](proof-to-exe.md) records 64 equal layout triples and a repeated search comparison on 2026-12-25 |
| Would the same proofs hold for Windows? | The official `verdict --mir` and the port `compile` produced Windows and Linux programs from the same MIR. This is not a verdict for the Windows runtime. The disk map was not tried |

So the engine keeps everything that decides in the proved libraries. The part that calls Windows stays thin and is tested by comparing pictures.
