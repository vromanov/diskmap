# 5. Only the opened folder shows items that take no room

## Question

Empty files, sparse files and the further names of a file take 0 bytes. A map draws by size. How are they seen?

## Decision

The opened folder has a grey strip for them, at most as high as a caption and an eighth of the room. Each has the
same share. Where they can't all be pointed at, the strip is one tile with their number. Folders drawn inside have
no strip.

## Why

A tile that can't be found helps nobody, and a strip in every folder would take room from the sizes.

## Rejected

- Tiles of the smallest weight among the others: each was 1 pixel wide.
- A smallest tile of 12 pixels.
