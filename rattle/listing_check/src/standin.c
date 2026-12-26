// A made-up Windows for `listing_check`. The first unit of a path picks what the folder does. A call that the contracts
// forbid ends the program, and so does a handle that is still open at the end.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

struct thread { uint32_t failed; };
struct handle { uint64_t value; };

enum { HANDLES = 64 };
static struct { int is_open; uint16_t what; int calls; } handles[HANDLES];
static uint32_t last_error;

static void broken(const char *contract) {
    fprintf(stderr, "a contract is broken: %s\n", contract);
    fflush(stderr);
    _exit(3);
}

static void all_closed(void) {
    for (int i = 0; i < HANDLES; i++)
        if (handles[i].is_open) broken("a handle is still open at the end");
}

// The check's last call. A Rattle program ends without telling its libraries, so nothing else would run at its end.
void standin_end(uint8_t wrong) {
    all_closed();
    if (wrong) {
        fflush(stdout);
        _exit(1);
    }
}

struct handle CreateFileW(const uint16_t *name, uint32_t access, uint32_t share, uintptr_t security, uint32_t disposition,
                          uint32_t flags, uintptr_t template_file) {
    if (access != 1 || share != 7 || security || disposition != 3 || flags != 0x02000000 || template_file)
        broken("CreateFileW opens a folder only for listing");
    size_t length = 0;
    while (name[length]) length++;
    // 'n': missing. 'l': a long path, which opens only if all of it arrived.
    if (name[0] == 'n' || (name[0] == 'l' && length != 1000)) {
        last_error = 2;
        return (struct handle){ UINT64_MAX };
    }
    for (int i = 0; i < HANDLES; i++)
        if (!handles[i].is_open) {
            handles[i].is_open = 1;
            handles[i].what = name[0];
            handles[i].calls = 0;
            return (struct handle){ 100 + i };
        }
    broken("too many open handles");
    return (struct handle){ 0 };
}

// One entry of `FILE_FULL_DIR_INFO` at byte `at`. Gives the byte after it, rounded up to 8.
static size_t entry(uint8_t *buffer, size_t at, const char *name, uint32_t attributes, uint64_t size, int is_last) {
    uint32_t name_bytes = 2 * (uint32_t)strlen(name);
    uint32_t next = is_last ? 0 : (68 + name_bytes + 7) / 8 * 8;
    memcpy(buffer + at, &next, 4);
    memcpy(buffer + at + 40, &size, 8);
    memcpy(buffer + at + 56, &attributes, 4);
    memcpy(buffer + at + 60, &name_bytes, 4);
    for (size_t i = 0; name[i]; i++) {
        buffer[at + 68 + 2 * i] = name[i];
        buffer[at + 69 + 2 * i] = 0;
    }
    return at + next;
}

static uint32_t fail(uint32_t error) {
    last_error = error;
    return 0;
}

static int slot(uint64_t handle) {
    if (handle < 100 || handle >= 100 + HANDLES || !handles[handle - 100].is_open) broken("the handle is not open");
    return (int)(handle - 100);
}

uint32_t GetFileInformationByHandleEx(uint64_t handle, uint32_t class_, uint8_t *buffer, uint32_t bytes) {
    int i = slot(handle);
    if ((class_ != 14 && class_ != 19) || bytes > 16384 || (uintptr_t)buffer % 8) broken("class 14 or 19 into an aligned buffer of its size");
    // A volume that can't give file numbers. 'v' says so, and 'w' answers as for an empty folder.
    if (class_ == 19) {
        if (handles[i].what == 'v') return fail(87);
        if (handles[i].what == 'w') return fail(2);
        if (handles[i].what == 'd') return fail(5);
        broken("class 19 only for a folder that refuses it here");
    }
    int call = handles[i].calls++;
    switch (handles[i].what) {
    case 'e': return fail(18);                  // an empty folder that ends at once
    case 'r': return fail(2);                   // an empty root, as some file systems answer
    case 'x': return fail(87);                  // a path that is a file
    case 'd': if (call == 1) return fail(5);    // rights are lost after the first buffer
              break;
    case 'b': {                                 // a chain that leaves the buffer
        uint32_t next = 1u << 20;
        memcpy(buffer, &next, 4);
        return 1;
    }
    default: break;
    }
    if (call == 0) {
        size_t at = entry(buffer, 0, ".", 16, 0, 0);
        at = entry(buffer, at, "..", 16, 0, 0);
        entry(buffer, at, "a", 32, 5, 1);
        return 1;
    }
    if (call == 1) {
        entry(buffer, 0, "sub", 16, 0, 1);
        return 1;
    }
    return fail(18);
}

uint32_t GetLastError(void) { return last_error; }

// What `numbers_name_files` asks. No case asks it, so each gives no answer.
uint32_t GetFinalPathNameByHandleW(uint64_t handle, uint16_t *path, uint32_t size, uint32_t flags) {
    slot(handle);
    return 0;
}

uint32_t GetVolumeInformationByHandleW(uint64_t handle, uintptr_t volume, uint32_t volume_size, uintptr_t serial, uintptr_t longest,
                                       uintptr_t flags, uint16_t *name, uint32_t size) {
    slot(handle);
    return 0;
}

uint32_t GetDriveTypeW(const uint16_t *root) { return 0; }

uint32_t CloseHandle(uint64_t handle) {
    handles[slot(handle)].is_open = 0;
    last_error = 0;
    return 1;
}
