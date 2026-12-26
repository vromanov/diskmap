# 3. When the program deletes, it goes through the Recycle Bin

Not built yet. The program only reads today.

## Question

A disk tool that deletes can destroy what can't be brought back. How may this one delete?

## Decision

Nothing is deleted before a person has seen the whole list, with its sizes, and said yes. Everything goes to the
Recycle Bin. What Windows can't put there, because it is too large or on a network, stays, and the program says so.

## Why

A mistake can be undone.

## Rejected

To delete directly, which frees the room at once.
