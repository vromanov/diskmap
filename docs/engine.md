# The GUI engine: parts and promises

The engine is written in Rattle, and the disk map is its first program. A proof can cover the parts that only compute. It can't cover Windows or the graphics driver, so those stay behind a thin edge.

```
Windows events -> focus and clicks -> tree of elements -> layout -> list of drawing commands -> renderer
                  \_____________________ proved ______________________________________/   \_ measured _/
```

The proved part is made of pure functions. `update(state, event)` gives the next state, and `view(state)` gives the drawing commands. They read no clock and no file, and change nothing that they weren't given. The state is passed on and not copied, so this costs no time and no memory. `rattle/patterns` has a small example.

| Step | Part | State |
|---|---|---|
| 1 | Layout: cuts a window into rectangles | proved, 15 of 15 deliberate bugs are refused |
| 2 | Tree of elements with handles that go stale safely | `rattle/tree` keeps the elements, `rattle/scene` the window as a list with depths |
| 3 | Events, focus, modal windows, password field | `rattle/scene`, `rattle/layers` and `rattle/field`. The state of a whole window is planned |
| 4 | Window and renderer, the disk map on top of the engine | planned |

## Promises

| Part | Promise | State |
|---|---|---|
| Layout | rectangles stay in the window, none overlap, and they leave no gap | proved |
| Layout | they keep the items' order, and each cut gives space by weight | proved |
| Layout | the item under the mouse is the right one | proved |
| Tree | a handle to a removed element gives "gone", never another element | proved in `rattle/tree` |
| Focus | it is only on an element that exists, is enabled, and is visible with all that is around it | proved in `rattle/scene` |
| Focus | Tab goes to the nearest active element after this one, or to the first one after the last | proved in `rattle/scene` |
| Modal window | no click and no key reaches what is under it, and a click gets lost only because of it | proved in `rattle/layers` |
| Password field | what is drawn depends only on the length of the text | proved in `rattle/field` |

## Speed

A proof bounds the number of steps, and a measurement gives the time. Each part needs both.

| Part | Bound on the steps | State |
|---|---|---|
| Finding a place in a sorted list | `2 ^ looks <= 2 * items + 1`, so 20 looks for a million items | proved in `rattle/search` |
| Layout of `n` items | `2 ^ looks <= 2 * n` for each cut, and there are `n - 1` cuts | the first is proved, the number of cuts is not |
| Element under the mouse | now it looks at every rectangle. Going down the tree of cuts takes only the depth | to be changed and proved |
| Tree | finding, adding and removing by handle take a fixed number of steps | none of them has a loop, and no promise says it |
| Frame | it handles only elements that changed, and with no change it does nothing | planned |

## Memory

| Promise | How | State |
|---|---|---|
| Finding the element under the mouse takes no memory | `limited_to no_effects` | proved |
| A frame takes no new memory | the caller owns the buffers, and the frame's functions have `no_effects` | proved for the layout (`tile_into`), Tab, clicks and drawing a field |
| Memory grows only when an element is added | the tree reuses the places of removed elements. After 4 billion removals a place is given up, so that no old handle works again | proved in `rattle/tree` |

`no_effects` also bans panics, system calls and threads. It can't bound the stack, so the depth of the tree gets its own limit.

## Renderer

The engine gives a list of drawing commands, and a renderer draws it. So the proved part doesn't know what draws.

| Renderer | Uses | When |
|---|---|---|
| GDI | the processor | first: the disk map has it already, and pictures can be compared pixel by pixel |
| Direct3D 11 | the graphics card | second: for animation, large windows and effects |

Calls to a renderer are calls to foreign code. Their contracts are assumptions, and nothing proves the driver. The time of a frame decides whether the second one is needed, so it is measured on both.
