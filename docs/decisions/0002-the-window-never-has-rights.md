# 2. A process of its own gets the administrator rights

## Question

The fast reading needs administrator rights. Who gets them?

## Decision

A small second process. It reads the file table, hands the tree to the window through a pipe, and ends. The window
stays open and never has the rights.

## Why

What deletes files later must never have the rights either, and the window is where that will be.

## Rejected

- To run the whole program as administrator.
- To check that the other end of the pipe is the process that started the reader. Whoever could pass the check that
  the reader makes now runs as the same person, and could start or change the window's process too.
