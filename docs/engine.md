# The GUI engine: parts and promises

The engine is written in Rattle, and the disk map is its first program. A proof can cover the parts that only compute. It can't cover Windows or the graphics driver, so those stay behind a thin edge.

```
Windows events -> focus and clicks -> tree of elements -> layout -> list of drawing commands -> renderer
                  \_____________________ proved ______________________________________/   \_ measured _/
```

The proved part is made of pure functions. `update(state, input)` changes the state, and `view(state)` gives the drawing commands. They read no clock and no file, and change nothing that they weren't given. The state is passed on and not copied, so this costs no time and no memory. `rattle/patterns` has a small example.

Every program runs in one loop. It gives the trait `Program` of `rattle/engine`: `update`, `make_room` and `view`. A program handles the
inputs that it knows and leaves all else to one last arm, so a new input of the engine touches no program. What each input means stands at
`Input` and `Key` in `rattle/engine/src/lib.rt`. The pure `Driver` of the same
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

## Ready parts and the gallery

A ready part is a proved library in the way of `rattle/switch`. The program puts it to a place that `flow` gives, passes it the events that
are its own, and lets it draw with its labels. A part says "draw again" exactly when it looks different. `draw` reads nothing but its place
and its look, so a part that says no has the same picture, although it can have changed inside: a button that is held and dragged off
looks at rest. The program decides which part hears a key, and it moves the focus from part to part.

A button and a checkbox (`rattle/button`) act when the left button of the mouse comes up over them after it went down over them, and on
Enter or Space when they have the focus. One that can't be used or isn't shown takes nothing. Proved: the exact state after each event,
when a part counts as used, "draw again" exactly when the look changes, and the exact commands of `draw`. The switch acts when the
mouse's button goes down.

A button stays lit under the mouse after a click, and goes out when the mouse leaves the window. After each click `shell` gives the mouse
back, and Windows says that as "came up outside". So a button that holds nothing ignores a release.

A list (`rattle/listbox`) has a selected row, and the wheel, the keys and a bar that can be dragged move it. It holds no row: it knows how
many there are and which are seen, and the program writes each seen label at the place that the list gives. So a million rows cost what a
hundred cost. How far a step of the wheel goes is Windows' setting, which the wheel's input brings along. A click on the bar beside the
thumb moves a page, and the thumb is at least a row high.

`rattle/gallery` is the second program on the engine, `out/gallery.exe` (`coil exe rattle/gallery_exe out/gallery.exe`, with `dark` or `light` for the colours).
It shows each ready part in each state: the first sample can be used, the others stand still.

## How to test a window

`out/hands.exe SCRIPT [FOLDER]` (`coil exe rattle/hands out/hands.exe`) starts a program on a desktop that nobody sees, plays a text file to it
and says what came out. Nobody's mouse or keyboard is used, and no window shows. `rattle/compare` opens its windows the same way.
The scripts of the gallery are in `rattle/gallery/scripts`. Each part gets one, and they run from the repo's folder in both themes:

    out/hands.exe rattle/gallery/scripts/switch.txt

| Line | What it does |
|---|---|
| `run PROGRAM.exe ARGUMENT...` | starts the program. Quotes keep an argument with spaces together |
| `size W H`, `scale PERCENT` | the size of the inside of the window, and the scale of its monitor |
| `theme dark`, `theme light` | the colours of this window alone. Windows' own setting stays |
| `key NAME` | such as `key Tab`, `key Shift+Tab`, `key Ctrl+A`. The program makes the typed character itself |
| `type TEXT` | the finished characters, as an input method delivers them |
| `move X Y`, `press X Y`, `release X Y`, `click X Y`, `right X Y` | the mouse, in the pixels of the inside. A held button looks held |
| `wheel X Y STEPS` | above 0 it is turned toward the person |
| `leave` | the mouse goes out of the window |
| `sizing RIGHT DOWN` | resizes with "Size" of the window's menu and the arrows, this many steps of 8 pixels. The first arrow of a side takes that edge, so below 0 it takes the left or the upper one |
| `stretch RIGHT DOWN` | drags the lower right corner of the border with the mouse, this many steps of 8 pixels |
| `still` | waits until two pictures in a row are the same, at most 5 s |
| `wait MS` | does nothing for MS milliseconds, at most 600000 |
| `until NAME SECONDS` | waits until the window is like NAME, a picture of this run or a .png file, at most SECONDS. For work that pauses, such as a long reading, where `still` ends too early |
| `picture NAME` | saves NAME.png in FOLDER, which is `out/hands/SCRIPT'S NAME` if it isn't given |
| `same NAME OTHER`, `differs NAME OTHER` | OTHER is a picture of this run, or a .png that `picture` saved, from the script's folder |
| `close` | closes the window. A program that doesn't end in 5 s is ended |

- It ends with 0 if all is as asked. It ends with 1 if a `same`, a `differs`, a `still`, an `until`, a resize or the program failed. It ends
  with 2 if the script is wrong: it names the line and what to write. All lines are read before the program starts.
- `sizing` and `stretch` fail if a step isn't drawn within 100 ms. They print the slowest and the mean step.
- A part of the window that lies off the hidden screen isn't painted there. Before a `picture`, write `size`, which moves the window back.
- `size` takes about 100 ms itself: `hands` waits for the program to be between two messages, twice.
- The program gets an empty folder of its own for kept maps, which is deleted after the run. The person's maps are not touched.
  `compare` and `bench` do the same: `driver` starts no program without such a folder, given to it as `LOCALAPPDATA`.
- The program ends with `hands`, also when `hands` is stopped. They share a job.
- No step changes files. To change them while the window is open, let the script take `picture ready` and then `until changed.png 30`.
  An outside program waits for ready.png to appear, and then changes the files.

## A window that a person resizes

Windows resizes a window in a loop of its own, inside of the window procedure. The procedure of the compiler's runtime only
queues what it is told, so inside of that loop the program draws nothing and hears no timer until the button comes up.

So `lent` takes the press on the border, and the "Size" of the window's menu when it comes as a message of its own, before
Windows does. It moves the edges itself, and has the window painted after each step. Measured on 2026-12-26 on the hidden
desktop, with two other programs proving on the same computer: a step is drawn in 14 to 17 ms in the mean, 25 ms at the worst,
from 1200 x 700 to 2220 x 1160, for the gallery and for the disk map of a small folder.

- The title bar still moves the window in Windows' loop, which keeps the snapping to the sides. Meanwhile the news wait.
- Lost with the loop: a top or bottom border dragged to the screen's edge no longer snaps to the whole height. A double click
  on it still does.
- Not tried: "Size" chosen in the window's menu by a person. If Windows sends that command and doesn't queue it, its own loop runs.
- `theme` is a message of our own, `WM_CHOOSE_COLOURS`, that every window of the engine understands.

What a hidden desktop can't show:

| What | What happens | How this is known |
|---|---|---|
| a part of the window beyond the screen | it is black. So `hands` puts the inside at the screen's corner and refuses a larger one | tried: 2528 x 1522 on a 2560 x 1440 screen |
| the theme of the title bar | it stays as Windows is set, also after `theme light`. The pictures don't have the title bar | tried with a whole-window picture |
| a real change of the monitor's scale | the program hears the message and draws larger. Windows does not enlarge the title bar | tried: `scale 200` |
| a missing `SetCapture` | a message goes to the window wherever the point is, so a drag beyond the window always arrives | from how `rattle/driver` posts it |
| the asking for `WM_MOUSELEAVE` | `leave` posts the message itself. `shell` asks Windows for it only while the real mouse is over the window | from `lent::Screen::watch_mouse_leaving`. Not tried with a real mouse |
| an input method (IME) | `type` posts finished characters. Composing and its window don't happen | from how it posts them. No input method was tried |
| a UAC prompt | it belongs to another desktop | not tried: tests ask for no rights |

One run of about 65 failed: inputs did nothing and the window did not close. 40 runs in a row after it passed, and the cause is not
known. A failed run that doesn't repeat is to be reported with its whole output.

## Promises

| Part | Promise | State |
|---|---|---|
| Gallery | the mouse, the wheel and the keys reach the switch, the button, the checkbox and the list that can be used, and no sample changes. Tab goes round the two halves, the button, the checkbox and the list. The count of uses grows with each use of the button. A new size places all parts anew, each inside the window. "Draw again" is said exactly when a part's state or the count changed | proved in `rattle/gallery` |
| Gallery | a picture is the background, each title and caption, each part, the count of uses and the line about the keys, each at its place and in this order. A frame takes no new memory | proved for `view` in `rattle/gallery`, for the area of each command. Which words stand in an area isn't promised |
| Switch between two | if it says that it needn't be drawn again, it is as before. A drawing adds at most six commands and no more text than its two labels | proved in `rattle/switch` |
| Button and checkbox | the exact state after each event. Used only by a release over one that was held, or by Enter or Space with the focus. "Draw again" exactly when the look changes. A button at most 3 commands, a checkbox 4, and no more text than the label | proved in `rattle/button` |
| List | the exact state after each event. "Draw again" exactly when the look changes. Never more rows seen than fit or than the program has room for. The rows stay inside the list, the thumb inside its bar. A frame takes no new memory | proved in `rattle/listbox`. That its time doesn't grow with the rows is measured by `check extremes` |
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
| Long lists | the visible rows take exactly one step for each row that shows | proved in `rattle/list`, measured with `rattle/gui_extremes`: a fixed 10-row window stays at about 0.09 µs while the list grows to a million rows, and a growing window takes about 0.56 ms |
| Pictures | comparing takes at most one step for each pixel, counting the colours and writing the file exactly one. Clearing the table of colours is a call of `std` | proved in `rattle/pictures` |
| Long lists | wheel, keys, the bar and focus keep the position valid and show the focused row | proved for `wheel`, `key`, `bar` and `focus_into_view` in `rattle/list` |
| Fixed frame buffers | a list has a fixed allocation, and push, clear and slices take no new memory | proved for `FrameList` in `rattle/buffer`, and used by `rattle/draw` |
| A disk-map frame takes no new memory after its buffers are allocated | `Picture` uses fixed-capacity lists, and the frame functions have `no_effects` and room preconditions | proved in `rattle/draw` and `rattle/map` |
| Tree | a handle to a removed element gives "gone", never another element | proved in `rattle/tree` |
| Steps | a function that counts its rounds in `Steps` can bound them for every input, and its caller can't lose them | proved in `rattle/steps`, used by the libraries with loops. `check promises` calls a loop that doesn't start with `steps.one()` a gap, and so a call that loses the steps of a neighbour |
| Tree | it stores: `add` refuses only with no free place and `grow` only when all numbers of places are used | proved in `rattle/tree`. Until 2026-12-25 a store that kept nothing met the contract |
| Focus | it is only on an element that exists, is enabled, and is visible with all that is around it | proved in `rattle/scene` |
| Focus | Tab goes to the nearest active element after this one, or to the first one after the last | proved in `rattle/scene` |
| Window | a click presses the active element on top at the point, Tab moves on, Enter presses what has the focus | proved in `rattle/window` |
| Window | an event says "draw again" exactly when something changed | proved in `rattle/window` |
| Window as a part of a larger one | Tab and Shift+Tab go on by one active element, and past the last or before the first none keeps the focus. The focus can be given to one element, or taken away | proved in `rattle/window` |
| Window | a drawing fits the buffer, keeps the order of the elements, and leaves the rest of the buffer | proved in `rattle/window`. Until 2026-12-25 `draw` of a window could return any count |
| Animation | its place is the share of its time that has passed, so a slow frame makes it coarser and never longer. A user event finishes it, and reduced motion finishes it at once | proved for `update` and `value` in `rattle/animation`, and for every program in `rattle/engine` |
| Switch between two | a click on a half and Enter on the half with the focus turn it, a click elsewhere changes nothing, Tab and Shift+Tab go from half to half and then leave it, and it draws exactly its two halves with their labels | proved in `rattle/switch` |
| Picture | it has each element that one can see once, in order, and no other | proved in `rattle/scene` |
| Window as a list | `add` takes every node that an element can hold | proved in `rattle/scene`. Until 2026-12-25 a list that refused every node below the first met the contract |
| Modal window | no click and no key reaches what is under it, and a click gets lost only because of it | proved in `rattle/layers` |
| Joined app | a click in a field puts the caret at the border nearest to it, by the letter ends that the edge measured. Ends that are not one for each character leave the caret. Keys go to the field with the focus | proved in `rattle/app` |
| Joined app | a modal window gets the key instead of the window beneath it, and closing it restores the focus | proved in `rattle/app` |
| Joined app | an event goes to exactly one element, or to none | proved in `rattle/app` |
| Joined app | a click on an active element names it, and a character or Backspace names the field with the focus. That field is still there afterwards. Without a target nothing changes | proved in `rattle/app` |
| Tree of folders | a folder has the size of all that it holds, or the largest number if that is too much. No listing breaks the tree | proved in `rattle/disk` |
| Tree of folders | beside its size on the disk a folder has the bytes of content of its files: what its listing said, and after `roll_up` with those of all folders below. A file has none. The tree keeps one number for each folder, found by a search among the folders' numbers | proved in `rattle/disk` and `rattle/scan` |
| Names of one file | of the names of one file, the bytes and the content stay with the name that has the fewest folders above it, then comes first by path. Paths are compared name by name from the top, unit by unit through the volume's table of capitals, then by the units. Each other name takes nothing and has its own kind. No two files of the tree are one file | proved in `rattle/disk`. That this order is a total one is not proved |
| Names of one file, listed | on the ordinary way the first listed name of a file number has its bytes and content, in the order of the listings, and each later one takes nothing. The order of the nodes is that of the listings: fewest folders above first. One bit per number. A listing that doesn't fit in a full tree has marked its numbers all the same | proved in `rattle/scan` |
| Names of one file, listed | file numbers count only if the folder's resolved path starts with a drive letter, the drive is removable, fixed or a RAM disk, and the file system is named `NTFS` | proved in `rattle/translate`, of what Windows says |
| Sizes on the disk | the size of an entry of a listing is `AllocationSize`, and the folder's content is the sum of `EndOfFile` of its files | proved in `rattle/translate`. That Windows fills these fields is measured, not promised |
| Packed files | an entry's size is asked for by name only if the listing says 0 on the disk and more than 0 held, and it is no link, sparse file or file of a cloud | proved in `rattle/translate`. That such a file is one that Windows packed is measured. The call is in `rattle/lent`, without a proof |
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
| Mark of a tile | a fill goes from the colour that it has without the mark to its own: at strength 0 each of its three parts is that of the first, at 1000 that of the second, and between them it lies between the two | proved for `fill_colour` in `rattle/draw` |
| Mark of a tile | the only fill of a frame that changes with the strength is the edge of the tile under the mouse, and it starts from the edge without the mouse. So at strength 0 the tiles look as without the mark | proved for `draw` in `rattle/map` |
| Zoom | the rectangle on the way from a tile to the area never leaves the area and always holds the tile. It is the tile at the start and the area at the end | proved for `grown` in `rattle/engine` |
| Tree through a pipe | a tree that is `sendable` arrives with the same nodes and names: the head, any progress messages and the sender's blocks, cut anywhere. `sendable` is a tree built by listings in the order of `take_folder`, with packed names and not summed up | proved in `rattle/handover` |
| Tree through a pipe | any bytes give the tree that `rattle/handover/specs` says, or its reason. The tree is built with `Tree::new`, `take_folder` and `add_children` only | proved in `rattle/handover` |
| Theme | dark and light palettes, contrast colours, and the system accent | proved in `rattle/draw` |
| Contrast | each text has at least 4.5 to each ground that it can stand on, in both themes: large, small and hint letters on the background, and those on what is on and on what is off. No accent colour of Windows is behind a text or in one: it only rings what has the focus | proved by `readable` in `rattle/draw/proofs`, with the curve of sRGB checked for each part of those colours |
| Light theme | what the palette doesn't name, such as a tile of the disk map, keeps its hue and is as strong as in the dark theme, only light: each part keeps its distance from the middle of the colour, and the middle turns over at 7/8 from white. Two parts of a colour keep their order, and grays stay gray | proved for `light_of` in `rattle/draw`, as a formula. The order and the grays follow from it |
| Contrast on tiles | the caption of a tile of the disk map has at least 4.5 to the tile, in both themes: over all eight colours and the gray, at each strength that a tile can have | proved by `tiles` in `rattle/map/proofs/Colours.antt`, for the colours that `base_colour`, `folder_strength` and `file_strength` give. The strengths 25 and 45 of the small items and the gray stand there as numbers |
| Edge | a found file is the right entry, and a link is never followed | proved in `rattle/translate` |
| Edge | `C:` typed alone means the drive, not the folder that is current on it | proved for `is_bare_drive` in `rattle/translate`. That `long_path` uses it isn't proved: `helper_test` checks it |
| Edge | a drive's numbers are asked only for `X:\` of a removable, fixed or RAM drive. Used is all allocation units but the free ones, and free the free ones | proved for `is_drive_root` and `space_of` in `rattle/translate`. The call is in `rattle/lent`, which has no promise: `helper_test` makes it for `C:` |
| Edge | one buffer of `FileFullDirectoryInfo` or `FileIdExtdDirectoryInfo` entries adds exactly its valid chain, in order, and accepts it when names have room. With file numbers each entry gets the number of its file: the low 48 bits of the file ID, or 0 for a folder, a link or a number over 32 bits. Without them each gets 0 | proved in `rattle/translate` |
| Picture of commands | room grows and never shrinks, and a picture that is large enough stays as it is. A text of a command is a part of the texts | proved in `rattle/draw` |
| Colours | a fill without a mark keeps the theme's colour at every strength | proved for `fill_colour` in `rattle/draw` |
| Driver | each input reaches the program exactly once, and a list of inputs in its order | proved for `step` and `feed` in `rattle/engine`, for any program |
| The whole check program | reading the made-up disk takes at most 41 steps, showing its map 986 and one use of each library 85 | proved in `rattle/whole`. Counted before the kept map: 36, 144 and 50 |
| Driver | the timer of the animation runs exactly while an animation is active | proved in `rattle/engine` |
| Driver | nothing is drawn again without a change, and the area that the program names is drawn again. If only the animation or the theme changed, the whole window is | proved in `rattle/engine` |
| Driver | a user's input ends a running animation, and less motion ends it at once. The release of the button and a typed character end it only if the program says that something changed, so a click that starts a zoom doesn't end it when the button goes up | proved in `rattle/engine` |
| Zoom | a program says only from which tile to which area, or back. A zoom starts at the value 0, where the window shows exactly the picture before. While it runs it only grows, or only shrinks. When its time is over there is none, so the window shows what `view` gives | proved for `step` and `moving` in `rattle/engine`, for any program |
| Zoom | each colour lies between the two pictures. The one on top is mixed in by a weight from 0 to 255: it rises from 0 on opening and falls from 255 to 0 on going back, so no colour changes at once at the end | the weight is proved for `step` and `moving` in `rattle/engine`. The mixing is `AlphaBlend` of Windows, which isn't proved |
| Zoom | with less motion no zoom ever runs and the marks are full, so the first frame after an input is what `view` gives. The click, back and the mark still work | proved for `step`, `moving` and `strength` in `rattle/engine` |
| Zoom | another input ends it, and so does a change of the program's picture or of the colours. The window is told to keep the picture before when it starts, and to give it back when it ends | proved for `step` in `rattle/engine`. That the window does it isn't proved |
| Disk map | another folder comes with a zoom out of its own tile, also when the click or Enter was on a file in it. Back zooms into the tile of the folder that was left, and without one there is no zoom | proved for `update` and `keyboard` in `rattle/map` |
| Messages | a message of Windows is the right input | proved for `input_of`, `class_of`, `screen_point` and `wheel_of` in `rattle/engine` |
| Messages | the wheel counts in whole steps toward the person, and what is less than a step is kept, so small turns of a touch pad add up and none gets lost | proved for `turned` in `rattle/engine` |
| Messages | a typed letter above `0xFFFF`, which Windows sends as two halves, comes as one character. A half with no other half and a control character don't come | proved for `typed` in `rattle/engine`. That `shell` keeps the first half between the two messages isn't proved |
| Messages | a release of the button also comes when Windows takes the mouse away, as a point outside of every window | proved for `input_of`. That `shell` takes the mouse while the button is down isn't proved |
| Messages | a mouse that left the window is a move to a point outside of every window | proved for `input_of`. That `shell` asks Windows to say it isn't proved |
| Disk map's program | what each input changes, when a move is animated, what is drawn while the disk is read and after, and that the picture has room | proved in `rattle/map`, for `Browser` |
| Listing a folder | all entries of all buffers, in the order of the calls, each once, or an unread listing: never a part as the whole. An empty folder is read and has no entries. The loop doesn't panic. A folder that the listing with file numbers doesn't read is listed without them, so numbers never turn it into an unread or an empty one | proved in `rattle/listing`, if Windows keeps the contracts below. That `list` ends is proved only for a disk whose folders end, which Windows doesn't promise |
| Pipe to the process with rights | the pipe is made for this computer only, with one place, only if no other has its name, and only for reading. Its client can't let the server act in its name. The numbers and program names that trust is decided on are answers of named calls | proved in `rattle/pipe`, if Windows keeps the contracts below |
| Pipe to the process with rights | a read gives the bytes that the wait for it counted, from the start of a buffer of 1 MB, never more. No read starts while one goes on, and dropping the server cancels it and waits. A write that says yes wrote all. No handle stays open, and no panic | proved in `rattle/pipe`, if Windows keeps the contracts below |
| Reading a volume | a piece of the asked length, which is the reader's block at the asked offset's place after reads that each started where the one before ended, or a reason: the error of a call that failed, a read that gave too little or too much, or a piece out of range. No read asks for more than the block has room for, and no handle or event stays open. No panic | proved in `rattle/volume`, if Windows keeps the contracts below. That a function ends isn't proved, as no contract says that a call of Windows returns |
| Edge | `WM_DPICHANGED` gives the new DPI from the low word of `wparam` | proved for `dpi_of` in `rattle/engine` |
| Edge | what Windows lends is given back: a handle, a font, a bitmap, the right to paint | the compiler refuses a program that forgets it, by the types in `rattle/lent` |
| Texts | the digits of a number read as that number, and a size is rounded down and has the right unit | proved in `rattle/words` |
| Password field | what is drawn depends only on the length of the text | proved in `rattle/field` |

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

`rattle/lent`, `rattle/disk_lent`, `rattle/shell`, `rattle/translate` and the programs that call Windows have no part in the verdict. The program covers only the contracts that it needs, on the one disk that it makes up. A contract can't say that `main` calls a library: the verdict says that each use in the crate meets its contract. `Folders::tell` promises nothing, so the program says nothing about the numbers that are told while a disk is read.

## The contracts against the known traps

The contracts and `specs/` of all libraries were read on 2026-12-25 against "Contracts that mislead" and "Known holes" in Rattle's `docs/THREAT_MODEL_DETAILS.md`. No pattern binds a constant or a literal, no `requires` names `.new` or contradicts itself, no clause is cut by `--`, and no file of `specs/` runs a tactic.

| Place | Trap | Harmful here | Why |
|---|---|---|---|
| `Standing` and `Full` in `map` | says less than it reads | yes, repaired | `Full` says now how each tile came into the list |
| `Does (Moved ..)` in `map` | says less than it reads | yes, repaired | the size and the DPI stay |
| `Clicked`, `Keyed`, `Erased` in `app` | says less than it reads | yes, repaired | `ClickNames` and `TypeNames` say which target is named |
| `add`, `grow`, `remove` in `tree`, `add` in `scene`, `draw` in `window` | says less than it reads | yes, repaired | see the promises above |
| `Folders::tell` in `scan` | `ensures { ⊤ }` | no | it only tells, and what it is told is in its `requires` |
| `Draws` in `map` | an existential over `Picture` ignores its invariant | no | the clauses fix the commands and the texts of both pictures that it names |
| `total_if` of `scan` | a quantifier reuses the parameter's name `tree` | no | every tree is meant |
| `field`, `types.DOT` | a constant is whatever the code defines | no | the promise is that only the length shows, which holds for any dot |
| `-` and `/` in clauses | `-` stops at 0, a division by 0 gives 0 | no | a `requires`, a condition or an invariant keeps each one in range, or the code saturates too |

## Speed

A proof bounds the number of steps, and a measurement gives the time. Each part needs both.

| Part | Bound on the steps | State |
|---|---|---|
| Finding a place in a sorted list | `2 ^ looks <= 2 * items + 1`, so 20 looks for a million items. The check that the list is sorted takes at most one step for each item | proved in `rattle/search`. `looks` is a real counter that the program prints, so it is no `Steps` |
| List of elements | the next element that can have the focus takes at most one step for each element, Tab at most two. What is at a point and the drawing commands take exactly one for each element | proved in `rattle/scene` |
| Window | Tab and a change of an element take at most two steps for each element. A click and the drawing commands take exactly one | proved in `rattle/window` |
| Windows on top of each other | a click takes at most one step for each window, a key at most one for each window above the focused one | proved in `rattle/layers` |
| Text field | a click takes at most one step for each letter before the caret and one more. Putting a letter in and taking it out are calls of `std`, which no bound counts | proved in `rattle/field` |
| Layout of `n` items | each cut has `2 ^ looks <= 2 * n`. The whole layout takes at most `n + (n - 1) * (2 + log2 (2 * n))` steps: a sum for each item, then for each cut its round, its looks and one item. The item under the mouse takes at most `min(n - 1, log2 (depth bound))` cuts of `1 + log2 (2 * n)` steps. A search of the rectangles stops at the hit | proved in `rattle/layout`. Counted: 100,000 equal sizes take 440,556 steps of 1,999,981, and 1,000 take 4,483 of 12,988. The bound is true but 3 to 5 times too large, and that of the item under the mouse up to 6 times |
| Small layouts | fixed waiting arrays avoid clearing the longest list | measured with `out/bench.exe`: new/old frame ratio 101% |
| General layout | exactly `5 * nodes - 3` steps: one for each parent, three for each child and one for each node | proved in `rattle/flow`, measured with `rattle/gui_extremes`: about 7 ms for a million nodes |
| Text | encoding takes one step for each scalar, the letter ends at most one. The caret takes at most one for each letter before it and one more. Fitting takes at most one for each kept letter. Wrapping takes at most five steps for two letters, lines and looks together. Copies are calls of `std`, which no bound counts | proved in `rattle/text`, measured with `rattle/gui_extremes`: at a million letters, about 1 to 3 ms for encoding, 1 ms for the letter ends, 0.3 ms for fitting or for a click, 5 to 6 ms for wrapping and 1.5 ms for IME insertion, on a loaded machine |
| Zoom | a frame copies two bitmaps and mixes one in, so its time doesn't grow with the tiles | measured on a map of 2,000 tiles at 1264 x 761: keeping the picture before 8 to 9 ms once, the first frame 11 to 12 ms, each later one 3 to 4 ms. `rattle/shell` has no proof |
| Long lists | visible rows take time only for the rows in the window | measured with `rattle/gui_extremes`: a fixed 10-row window stays at about 0.09 µs while the list grows to a million rows, and a growing window takes about 0.56 ms |
| Item under the mouse | it goes down the tree of cuts, so it takes only the depth. For 100,000 points and 20 items: 725 µs before, 43 µs now | proved to be the right item |
| Depth of the tree of cuts | `2 ^ depth <= 2 * items * (2 * total + 1) ^ 2` for every input. It was 10,000 for 9,999 empty items and one of 1 byte, which overflowed the stack of the Rust version. Now a loop with at most 323 waiting halves does the work, and a million such items take 14 ms | proved in `rattle/layout` |
| Window with 1,000 elements | Tab 0.9 µs, click 0.8 µs, list of drawing commands 1.6 µs. With 100,000 elements 4, 57 and 116 µs | measured with `rattle/window_bench`, on Linux |
| App events | a click takes at most one step for each window, one for each element of the largest window and one for each letter of the longest text. Tab takes at most one for each window and two for each element of the largest window. A key, Backspace and Enter take at most one for each window | proved in `rattle/app`, measured with `rattle/gui_extremes`, on Linux |
| Tree | finding, adding and removing by handle take a fixed number of steps | no loops, and `check promises rattle/tree` reports `once` for each operation |
| Tree of folders | adding a listing takes two steps for each entry. All calls of `take_folder` together take one for each node. `roll_up` takes one for each node but the first, a path one for the node and one for each folder above, and the large children one for each child | proved in `rattle/disk`. The sort of the large children is a call of `std`, which no bound counts |
| Frame lists | adding a slice takes one step for each item | proved in `rattle/buffer` |
| Words and numbers | a text takes one step for each byte, a number two for each of its digits, and a size at most 23 | proved in `rattle/words`. A size has at most 13 units, as `16777215.9 TB` |
| Text of a frame | `say` and `say_units` take one step for each byte or unit, `say_room` one for each unit from its mark, `say_number` two for each digit, `say_size` at most 23 | proved in `rattle/draw` |
| Tiles of a folder | a folder of `c` entries takes at most `4 * (c + 1) + c * (2 + log2 (2 * (c + 1)))` steps, one item more than it has for the tile of what a kept map left out: all entries to sort out the large ones, then the layout and a tile for each size. A window takes 2 steps, one for each tile, and that bound for the shown folder and for each folder that is opened. The entries that are too small for a tile still count | proved in `rattle/map` for `fill` and `arrange`. Counted: a flat folder of 100,000 files takes 840,558 steps of 2,399,983 with equal sizes and 398,582 of 2,339,984 with doubling ones, so the bound is 3 to 6 times too large |
| Item under the mouse on the map | at most one step for each tile, and the number is exact: the steps and the place of the found tile add up to the number of tiles | proved in `rattle/map` for `tile_at` |
| Input of the disk map | once the tree is there, an input looks at the tiles at most once. Only another folder or window makes them anew, at the cost above. Going back also looks at the new tiles once, for the tile of the folder that was left | proved in `rattle/map` for `Browser`, against the ghost bounds of the trait `Program` |
| Frame of the disk map | `make_room` takes one step for each tile, and one for each folder on the two paths of the header. `draw` takes one for each tile and those of its caption, then those of the header | proved in `rattle/map` |
| Driver | a list of inputs takes one step for each, and those of the program's `update`. A frame takes those of `make_room` and `view` | proved in `rattle/engine`, for any program |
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

| Promise | How | State |
|---|---|---|
| Finding the element under the mouse takes no memory | `limited_to no_effects` | proved |
| A frame takes no new memory | the caller owns the buffers, and the frame's functions have `no_effects` | proved for the layout (`tile_into`), Tab, clicks and drawing a field |
| A fixed frame buffer takes no new memory after construction | `FrameList` allocates `capacity` places once. `push`, `extend`, `clear` and `as_slice` have `no_effects` | proved in `rattle/buffer` |
| Text added to a fixed buffer takes no new memory | `push_ascii`, `push_number` and `push_size` in `rattle/words` have `no_effects` and room preconditions | proved in `rattle/words` |
| Memory grows only when an element is added | the tree reuses the places of removed elements. After 4 billion removals a place is given up, so that no old handle works again | proved in `rattle/tree` |

A zoom keeps two bitmaps as large as the window, at 4 bytes a pixel: 7.7 MB at 1264 x 761 and 66 MB at 3840 x 2160. That is counted, not measured. The driver orders them back when the zoom ends, and a `Canvas` that isn't given back doesn't compile.

`check extremes rattle/gui_extremes` measures it too. At a million scalars, the text cases take 4.2 MB for encoding, 3.9 MB for the letter ends, 3.9 MB for fitting, 23.8 MB for wrapping. IME insertion into a text of 16 million takes 125 MB. A scan takes 100 MB: the tree, and the listings of one round. A new layout takes 31 MB: 32 bytes for each item, as its contract says. A BMP file takes 4 bytes for each pixel.

Counting a file with several names once costs memory on the ordinary way: each entry carries the number of its file, and the scan keeps one bit for each number. On `C:/Windows` (numbers up to 22 million) the peak is 123.4 MB against 111.8 MB without the numbers, 10% more, and the time is 2% more (measured 2026-12-26, medians, 30 pairs of runs in turns). About 11 MB of the peak are the listings of one round. Smaller rounds give 6 MB of them back, but take 5 to 7% longer, so the rounds stay at 4,096. The set of numbers is reserved at the start, so it is never held twice while it grows.

The ordinary scan of a whole real `C:`, 19.7 million files, without rights, warm, one program after the other (measured 2026-12-26 at `abc7871`, one run each). Windows said 3,690 GB used before and 3,699 GB after. 537 folders could not be read.

| | time | peak | near the end | sum of the files |
|---|---|---|---|---|
| before (`35e025a`) | 85.3 s | 2,017 MB | 1,506 MB | 4,498 GB, about 800 GB more than the disk uses |
| with sizes on the disk, each file once | 84.7 s | 2,022 MB | 1,510 MB | 3,637 GB on the disk, holds 3,672 GB: 53 to 62 GB less than the disk uses |

The window gives what a read freed back to Windows before it packs the kept map (`std::alloc::release_kept`). On `C:/Windows`, medians of 7 runs in turns (2026-12-26): peak 128.7 MB against 136.5 MB without the call and 120.5 MB of `35e025a`, and after the scan it holds 88 MB against 130 MB and 116 MB. The rest of the peak above `35e025a` is the file numbers, during the scan.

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

`rattle/lent` and `rattle/disk_lent` still call 47 functions of Windows with no contract:

| For | Functions |
|---|---|
| Settings and paths | `RegGetValueW`, `RegSetKeyValueW`, `GetFullPathNameW` |
| Drawing and text | `CreateFontW`, `CreateCompatibleDC`, `CreateCompatibleBitmap`, `SelectObject`, `DeleteObject`, `DeleteDC`, `GetStockObject`, `GetTextExtentExPointW`, `SetDCBrushColor`, `SetTextColor`, `SetBkMode`, `FillRect`, `DrawTextW`, `BitBlt`, `AlphaBlend` |
| Window and input | `GetModuleHandleW`, `LoadCursorW`, `RegisterClassW`, `CreateWindowExW`, `ShowWindow`, `SetWindowPos`, `GetMessageW`, `TranslateMessage`, `DispatchMessageW`, `BeginPaint`, `EndPaint`, `InvalidateRect`, `GetDC`, `ReleaseDC`, `GetClientRect`, `GetWindowRect`, `SetTimer`, `KillTimer`, `GetKeyState`, `SystemParametersInfoW`, `GetDpiForWindow`, `SetProcessDpiAwarenessContext`, `QueryPerformanceFrequency`, `QueryPerformanceCounter`, `SetCapture`, `ReleaseCapture`, `ScreenToClient` |
| Desktop | `DwmSetWindowAttribute`, `DwmGetColorizationColor` |

The port's `windows` crate, which loads a library and calls what the two name, is outside this list.

## What the proof says about the Windows program

One compiler proves and makes the exe, built here from the port's sources. Its verdicts are about `x86_64-linux`, and it can compile the same MIR for Windows. No theorem covers `diskmap-rattle.exe` or its runtime.

For `rattle/whole`, the machine code of each function in the `.exe` is that of the proved Linux program: 714 of 714 functions, tried on 2026-12-25. 19 of them call the system
layer, which is another on Windows and has no proof. [proof-to-exe.md](proof-to-exe.md) says how.

| Question | Answer |
|---|---|
| Can the exe get a verdict of its own? | No. It needs a proved model of Windows, a runtime and a linker, and the port has none of the three |
| What is the best that one can say? | "The functions are the proved ones. The runtime, the linker and Windows are trusted." For `rattle/search` and a layout probe, both compiled targets matched the usual output on the tested inputs. [proof-to-exe.md](proof-to-exe.md) records 64 equal layout triples and a repeated search comparison on 2026-12-25 |
| Would the same proofs hold for Windows? | The official `verdict --mir` and the port `compile` produced Windows and Linux programs from the same MIR. This is not a verdict for the Windows runtime. The disk map was not tried |

So the engine keeps everything that decides in the proved libraries. The part that calls Windows stays thin and is tested by comparing pictures.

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

