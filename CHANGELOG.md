# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/).

## [Unreleased]

The first version that others can use.

### Added

- A map of a folder or a drive: nested rectangles as large as what each item takes on the disk.
- Mouse and keyboard: open a folder, go back, read again with F5.
- A fast reading of an NTFS drive from its file table, with administrator rights, in a process of its own.
- The map of the last time, shown at once at the next start.
- Sizes on the disk: compressed and sparse files count what they take, and a file with several names counts once.
- At the root of a drive, the used space that no file explains and the free space.
- `--scan` and `--table` for totals on the command line, and `--made` for a drive that exists in memory only.
- The Apache License 2.0.

### Changed

- The crates lie in `crates/`.
