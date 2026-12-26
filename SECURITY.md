# Security

## Report a problem in private

Open the **Security** tab of this repository and choose **Report a vulnerability**. Only the maintainers see the
report. Don't open a public issue for a security problem.

Say what you did, what happened, and which version or commit you used. The maintainer,
[@vromanov](https://github.com/vromanov), answers in the report. Only the newest release, and `main`, get fixes.

## What to know

- With your consent a second process gets administrator rights and reads the file table of a volume. It opens the
  volume for reading only, and writes only into the window's pipe.
  [How it works](docs/design/reading-a-disk.md#the-fast-way).
- The kept maps in `%LOCALAPPDATA%\Disk map` hold names and sizes of your files.
- The programs are not signed. Check a download against `SHA256SUMS`.

## What the proofs cover

The build proves the promises that stand in the source of the libraries, for their Linux build. A report that a
proved promise doesn't hold is the most serious kind.

The proofs don't cover:

- anything that a promise doesn't say,
- `diskmap.exe`: it comes from the same source through a compiler step that no theorem covers,
- `crates/diskmap`, `disk_lent` and `store`, which call Windows and promise nothing,
- Windows. The proofs take for granted that its functions keep the contracts written for them, and one false
  contract makes a proof that rests on it worthless,
- the Rattle compiler's and prover's own correctness, and the hardware.
