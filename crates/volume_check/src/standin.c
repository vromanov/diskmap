// A made-up Windows for `volume_check`. The first unit of a path picks what a volume does. A call that the contracts forbid
// ends the program, and so does a handle or an event that is still open at the end. It has too what no contract says:
// past the file cache a read fails unless its offset, its length and its memory are at multiples of 4096.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

struct thread { uint32_t failed; };
struct overlapped { uint64_t internal, high, offset; uint64_t event; };

enum { SLOTS = 64, FIRST_HANDLE = 100, FIRST_EVENT = 1000, LENGTH = 100000, DIRECT = 0x20000000 };
static struct { int is_open; uint16_t what; int direct; } handles[SLOTS];
// What an event's read does when it is waited for.
static struct { int is_open; int is_pending; uint8_t *place; uint64_t offset; uint32_t count; } events[SLOTS];
static uint32_t last_error;

static void broken(const char *contract) {
    fprintf(stderr, "a contract is broken: %s\n", contract);
    fflush(stderr);
    _exit(3);
}

static void all_closed(void) {
    for (int i = 0; i < SLOTS; i++)
        if (handles[i].is_open || events[i].is_open) broken("a handle or an event is still open at the end");
}

// The check's last call. A Rattle program ends without telling its libraries, so nothing else would run at its end.
void standin_end(uint8_t wrong) {
    all_closed();
    if (wrong) {
        fflush(stdout);
        _exit(1);
    }
}

// The byte of the made-up volume at this place.
static uint8_t byte_at(uint64_t at) { return (uint8_t)(at % 251); }

uint64_t CreateFileW(const uint16_t *name, uint32_t access, uint32_t share, uintptr_t security, uint32_t disposition,
                     uint32_t flags, uintptr_t template_file) {
    if (access != 0x80000000u || share != 7 || security || disposition != 3 || (flags & ~DIRECT) != 0x40000000 || template_file)
        broken("CreateFileW opens only for reading");
    size_t length = 0;
    while (name[length]) length++;
    // 'n': missing. 'l': a long path, which opens only if all of it arrived.
    if (name[0] == 'n' || (name[0] == 'l' && length != 1000)) {
        last_error = 2;
        return UINT64_MAX;
    }
    for (int i = 0; i < SLOTS; i++)
        if (!handles[i].is_open) {
            handles[i].is_open = 1;
            handles[i].what = name[0];
            handles[i].direct = (flags & DIRECT) != 0;
            return FIRST_HANDLE + i;
        }
    broken("too many open handles");
    return 0;
}

uint64_t CreateEventW(uintptr_t security, uint32_t manual, uint32_t initial, uintptr_t name) {
    if (security || manual != 1 || initial || name) broken("CreateEventW makes an event without a name");
    for (int i = 0; i < SLOTS; i++)
        if (!events[i].is_open) {
            events[i].is_open = 1;
            events[i].is_pending = 0;
            return FIRST_EVENT + i;
        }
    broken("too many events");
    return 0;
}

static int slot_of_handle(uint64_t handle) {
    if (handle < FIRST_HANDLE || handle >= FIRST_HANDLE + SLOTS || !handles[handle - FIRST_HANDLE].is_open)
        broken("the handle is not open");
    return (int)(handle - FIRST_HANDLE);
}

// A read writes its bytes only when it is waited for, so that a read that isn't waited for gives none.
uint32_t ReadFile(uint64_t handle, uint8_t *place, uint32_t bytes, uint32_t *count, struct overlapped *pending) {
    int i = slot_of_handle(handle);
    if (count) broken("an overlapped read asks for no count");
    if (pending->event < FIRST_EVENT || pending->event >= FIRST_EVENT + SLOTS || !events[pending->event - FIRST_EVENT].is_open)
        broken("the event is not open");
    int e = (int)(pending->event - FIRST_EVENT);
    if (events[e].is_pending) broken("a read starts while another one of this event goes on");
    // Past the file cache Windows refuses what isn't whole pages.
    if (handles[i].direct && (pending->offset % 4096 || bytes % 4096 || (uintptr_t)place % 4096)) {
        last_error = 87;
        return 0;
    }
    uint16_t what = handles[i].what;
    if (what == 'e') {
        last_error = 1117;
        return 0;
    }
    if (pending->offset >= LENGTH) {
        last_error = 38;
        return 0;
    }
    // Windows may read less than it was asked: here at most two pages.
    uint32_t most = handles[i].direct ? 8192 : 1000;
    uint32_t read = bytes < most ? bytes : most;
    if (read > LENGTH - pending->offset) read = (uint32_t)(LENGTH - pending->offset);
    events[e].is_pending = 1;
    events[e].place = place;
    events[e].offset = pending->offset;
    events[e].count = read;
    // 'p': the read goes on after the call.
    if (what == 'p') {
        last_error = 997;
        return 0;
    }
    return 1;
}

uint32_t GetOverlappedResult(uint64_t handle, struct overlapped *pending, uint32_t *count, uint32_t wait) {
    int i = slot_of_handle(handle);
    if (wait != 1) broken("GetOverlappedResult waits");
    int e = (int)(pending->event - FIRST_EVENT);
    if (e < 0 || e >= SLOTS || !events[e].is_pending) broken("there is no read to wait for");
    events[e].is_pending = 0;
    // 'w': the read fails after it started. 'z': it gives no byte.
    if (handles[i].what == 'w') {
        last_error = 38;
        return 0;
    }
    if (handles[i].what == 'z') {
        *count = 0;
        return 1;
    }
    for (uint32_t k = 0; k < events[e].count; k++) events[e].place[k] = byte_at(events[e].offset + k);
    *count = events[e].count;
    return 1;
}

uint32_t GetLastError(const struct thread *thread) {
    if (thread->failed != 1) broken("GetLastError is asked only directly after a failed call");
    return last_error;
}

uint32_t CloseHandle(uint64_t handle) {
    if (handle >= FIRST_EVENT && handle < FIRST_EVENT + SLOTS) {
        if (!events[handle - FIRST_EVENT].is_open) broken("an event is closed twice");
        if (events[handle - FIRST_EVENT].is_pending) broken("an event is closed while its read goes on");
        events[handle - FIRST_EVENT].is_open = 0;
        return 1;
    }
    handles[slot_of_handle(handle)].is_open = 0;
    return 1;
}

uint32_t GetVolumeInformationW(const uint16_t *root, uint16_t *volume_name, uint32_t volume_size, uint32_t *serial,
                               uint32_t *longest, uint32_t *flags, uint16_t *name, uint32_t size) {
    if (volume_name || volume_size || serial || longest || flags || size > 16)
        broken("GetVolumeInformationW is asked only for the file system's name");
    if (root[0] != 'f') {
        last_error = 3;
        return 0;
    }
    const char *is = "NTFS";
    for (int i = 0; i < 5; i++) name[i] = (uint16_t)is[i];
    return 1;
}
