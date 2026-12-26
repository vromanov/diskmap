# 4. The listing uses the documented functions of Windows

## Question

Is `ntdll`, below the documented functions, needed to list folders fast?

## Decision

No. The program calls `CreateFileW` and `GetFileInformationByHandleEx`.

## Why

Measured with 8 threads on 30,000 folders, the documented functions took 312 ms and `NtQueryDirectoryFile` 313 ms.
Most of the time goes into opening each folder, which both do.

## Rejected

`NtOpenFile` with `NtQueryDirectoryFile`, and `FindFirstFileExW`, which took 522 ms.
