# How the disk map reads a disk

This page is about the design that spans several crates. What a single part does stands at the top of its source file.

## Two ways

| Way | How | Needs | Crates |
|---|---|---|---|
| ordinary | lists folder by folder, on 8 threads | nothing | `listing`, `translate`, `scan` |
| fast | reads the NTFS master file table of the volume | NTFS, the root of a drive, administrator rights | `volume`, `ntfs`, `pipe`, `handover`, `rights` |

Both end in the same tree (`disk`), which `map` draws. The window starts with the ordinary way. At the root of an
NTFS drive it also asks Windows for the rights. After a yes the ordinary reading stops, and after a no it goes on.

## The ordinary way

`scan` reads in rounds. A round takes up to 4,096 folders, lists them on 8 threads with `thread::join`, and then one
thread adds the listings in the order of the folders. So there is no lock, and the number of threads doesn't change
the tree.

Why 8 threads: more of them made NTFS make the threads wait for each other. 6 to 8 were the fastest, and 64 threads
took as long as 8 and half as many processor cycles again.

A large round can take seconds on a cold disk, so the program adds up each listing as it arrives, and the window
shows it at once.

## The fast way

The window never gets the rights. It starts `diskmap.exe --hand-over NUMBER C:`, which Windows gives the rights,
and which only reads. That process sends the tree back through a named pipe:

- The command line holds a number and a volume, never a path to write to.
- The window takes only the process that it started as the other end of the pipe.
- The process writes only into a pipe whose maker runs the same program.
- While it reads, it writes nothing into the pipe every 20 ms. That fails once the window is gone, and it ends.

The tree crosses the pipe as a stream of bytes (`handover`). Any bytes give the specified tree or a reason, so a
damaged stream can't break the window.

## The kept map

After each reading the program keeps a small map: every folder and file that is large enough to be seen on a 4K
screen, and for each folder one item for the rest. The next start shows it at once, and reads anew behind it. F5
does the same with the map that is shown, so two whole trees are never in memory.

## A made drive

`made` is a drive that is a pure function of a number: folders, files, names and sizes. `made_disk` gives it the
buffers that Windows' listing gives, and `made_volume` the bytes of an NTFS volume. So the tests read 20 million
files without a disk: `diskmap.exe --made-check SEED FILES`.
