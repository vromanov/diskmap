# 1. Tests don't read a real drive

## Question

A disk tool is tested by reading disks. Which disk do its tests read?

## Decision

No test reads a drive as a whole. The scan, the reading of the file table and the window get a made drive in memory,
`made`. What has to be real, such as compressed files and links, uses a small folder that the test makes.

## Why

Reading a whole drive costs time and wears it, the files on it change between two runs, and they are private. A made
drive states its own totals, so each run can be compared with them.

## Rejected

To test on the system drive and compare with the figures of Windows.
