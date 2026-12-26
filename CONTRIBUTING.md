# Contributing

Thank you for looking. A contribution is under the [Apache License 2.0](LICENSE), the license of the repository, as
its section 5 says. There is no other agreement to sign. Everyone who takes part follows the
[code of conduct](CODE_OF_CONDUCT.md).

For a bug or an idea, open an issue. For a change larger than a fix, open the issue first, so that we agree on what
it has to do.

## Build

You need `coil`, from [rattle-coil](https://github.com/vromanov/rattle-coil), and the four clones side by side, as
the [README](README.md#from-source) shows. `crates/crates.paths` names where the other crates are.

```
coil exe crates/diskmap out/diskmap.exe
```

## Check the proofs

```
coil all crates                  # the proof of each crate, then its planted bugs
coil trial crates/scan           # the open goals of one crate, in seconds
coil build crates/whole          # one program over the libraries, which shows a promise that is too weak
```

A passing `coil trial` is a quick look, not a proof. [docs/promises.md](docs/promises.md) lists the promises.

## Rules

- Say "proved" only after `coil build`, and name the promise. A library that builds can still have a wrong
  contract: only a program that uses it shows that, such as `crates/whole`.
- New code is Rattle (`.rt`). Don't add Rust twins of the libraries.
- No path of your computer goes into a file.

## Test on Windows

What calls Windows has no proof, so a program tries it. No test reads a drive as a whole, and none asks for
administrator rights. Give each one a folder of your own that you can delete.

```
coil exe crates/volume_probe out/volume_probe.exe
.\out\volume_probe.exe FOLDER
```

| Program | Arguments | Tries |
|---|---|---|
| `listing_probe` | `EMPTY_FOLDER LONG_FOLDER A_FILE WALKED_FOLDER...`, full paths. `LONG_FOLDER` has a path of more than 511 characters | the listing of a folder |
| `volume_probe` | `FOLDER` | reading a volume, with a file in its place |
| `pipe_probe` | `FOLDER` | the pipe and the start of a process |
| `store_probe` | `FOLDER` | the file of the kept map |
| `diskmap:helper_test` | `IMAGE SQUATTER DISKMAP`: an NTFS image, a copy of `helper_test.exe` under another name, and `diskmap.exe` | the process with rights, without rights |

The repository has no NTFS image. Make a small one, for example with a virtual disk in Disk Management.

The window is tested with `hands` of [gui-hands](https://github.com/vromanov/gui-hands), which plays a script to it on
a desktop that nobody sees:

```
..\gui-hands\out\hands.exe tests\mark.txt
```

Never start `diskmap.exe` in a test without a folder or an image: with nothing it opens `C:\`.

## How a promise is written

`requires` says what the caller has to know, and `ensures` what is true afterwards. The body has to meet them for
every input. Describe the whole answer: a clause that a lazy body also meets says too little. Each function with a
loop counts its steps and bounds them in a clause named `fast`. Each new promise gets a planted bug in the crate's
`bugs.toml`: a wrong version of the code that the promise has to refuse.

## The flow

- `main` always builds.
- Work on a short branch named `area/what`, such as `map/zoom`.
- The first line of a commit is `area: what it does`, in the imperative, at most 72 characters. The body says why.
- A pull request with passing checks is merged by squash, and the branch is deleted.
- Outside contributors work in a fork.

The full check runs on your computer with `coil all`. GitHub gives a free account no branch rules for a private
repository, so while this repository is private the flow is kept by hand. Once it is public, the maintainer turns
the rules on with one command:

```
gh api repos/{owner}/{repo}/rulesets --method POST --input .github/ruleset.json
```

## A pull request needs

- `coil all crates` with the same result as `main`, or better,
- for a new or changed promise, a planted bug that it refuses,
- a test on real Windows for a change to a call of Windows,
- a line in [CHANGELOG.md](CHANGELOG.md) under `Unreleased`, if a user notices the change.

## Versions and releases

Versions follow [Semantic Versioning](https://semver.org/), from `0.1.0`. A release has
`diskmap-X.Y.Z-windows-x64.zip` and `SHA256SUMS`. A pull request sets the version and moves the lines of
`Unreleased` under it in the changelog, and after the merge the maintainer tags `main` with `vX.Y.Z`.
