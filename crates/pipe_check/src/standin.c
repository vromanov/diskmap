// A made-up Windows for `pipe_check`, with one side of each pipe in the same program. The last unit of a pipe's name picks
// what goes wrong. A call that the contracts forbid ends the program, and so does what no contract says: a second read while
// one goes on, a wait for nothing or one that never ends, a handle closed while its operation goes on, and a handle that is
// still open at the end.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

struct thread { uint32_t failed; };
struct overlapped { uint64_t internal, high, offset; uint64_t event; };
struct text { uint16_t units[32768]; };
struct info {
    uint32_t size, mask;
    uint64_t window;
    const struct text *verb, *file, *parameters;
    uint64_t directory, show, instance, list, class_name, class_key, hot_key, icon, process;
};

enum kind { FREE, SERVER, EVENT, CLIENT, PROCESS };
enum pending { NOTHING, CONNECT, READ };
enum { OBJECTS = 64, FIRST = 100, NAME = 64, QUEUE = 1 << 16, TAKEN_AT_ONCE = 700, GIVEN_AT_ONCE = 500 };

static struct object {
    enum kind kind;
    // A pipe's server.
    uint16_t name[NAME];
    uint16_t what;
    int has_client, client_gone, is_cancelled;
    enum pending pending;
    uint8_t *place;
    uint32_t room;
    struct overlapped *overlapped;
    uint8_t queue[QUEUE];
    size_t head, tail;
    // A client's pipe, and a process' number and how often it was looked at.
    int pipe;
    uint32_t id;
    int looks;
} objects[OBJECTS];
static uint32_t last_error;

static void broken(const char *contract) {
    fprintf(stderr, "a contract is broken: %s\n", contract);
    fflush(stderr);
    _exit(3);
}

static void all_closed(void) {
    for (int i = 0; i < OBJECTS; i++)
        if (objects[i].kind != FREE) broken("a handle is still open at the end");
}

// The check's last call. A Rattle program ends without telling its libraries, so nothing else would run at its end.
void standin_end(uint8_t wrong) {
    all_closed();
    if (wrong) {
        fflush(stdout);
        _exit(1);
    }
}

static int new_object(enum kind kind) {
    for (int i = 0; i < OBJECTS; i++)
        if (objects[i].kind == FREE) {
            memset(&objects[i], 0, sizeof objects[i]);
            objects[i].kind = kind;
            return i;
        }
    broken("too many handles");
    return 0;
}

static struct object *object(uint64_t handle, enum kind kind) {
    if (handle < FIRST || handle >= FIRST + OBJECTS || objects[handle - FIRST].kind != kind)
        broken("the handle is not open, or is of another kind");
    return &objects[handle - FIRST];
}

static uint32_t fails(uint32_t error) {
    last_error = error;
    return 0;
}

static int same_name(const uint16_t *a, const uint16_t *b) {
    while (*a && *a == *b) a++, b++;
    return *a == *b;
}

uint64_t CreateNamedPipeW(const struct text *name, uint32_t open_mode, uint32_t pipe_mode, uint32_t instances, uint32_t out_size,
                          uint32_t in_size, uint32_t timeout, uint64_t security) {
    if (open_mode != 0x40080001u || pipe_mode != 8 || instances != 1 || security) broken("the pipe is open to others");
    size_t length = 0;
    while (name->units[length]) length++;
    uint16_t what = length ? name->units[length - 1] : 0;
    // 'f': the pipe can't be made. So it is when the name is taken.
    int is_taken = 0;
    for (int i = 0; i < OBJECTS; i++)
        if (objects[i].kind == SERVER && same_name(objects[i].name, name->units)) is_taken = 1;
    if (what == 'f' || is_taken) {
        last_error = 5;
        return UINT64_MAX;
    }
    int i = new_object(SERVER);
    memcpy(objects[i].name, name->units, (length < NAME - 1 ? length : NAME - 1) * sizeof(uint16_t));
    objects[i].what = what;
    return FIRST + i;
}

uint64_t CreateEventW(uint64_t security, uint32_t manual, uint32_t initial, uint64_t name) {
    if (security || manual != 1 || initial || name) broken("CreateEventW makes an event without a name");
    return FIRST + new_object(EVENT);
}

uint32_t CloseHandle(uint64_t handle) {
    if (handle < FIRST || handle >= FIRST + OBJECTS || objects[handle - FIRST].kind == FREE) broken("a handle is closed twice");
    struct object *closed = &objects[handle - FIRST];
    if (closed->kind == SERVER && closed->pending != NOTHING) broken("a pipe is closed while its operation goes on");
    for (int i = 0; i < OBJECTS; i++)
        if (objects[i].kind == SERVER && objects[i].pending != NOTHING && objects[i].overlapped->event == handle)
            broken("an event is closed while its operation goes on");
    if (closed->kind == CLIENT && objects[closed->pipe].kind == SERVER) objects[closed->pipe].client_gone = 1;
    closed->kind = FREE;
    return 1;
}

uint32_t GetLastError(const struct thread *thread) {
    if (thread->failed != 1) broken("GetLastError is asked only directly after a failed call");
    return last_error;
}

static int is_over(struct object *pipe) {
    if (pipe->is_cancelled) return 1;
    if (pipe->pending == CONNECT) return pipe->has_client;
    return pipe->head != pipe->tail || pipe->client_gone;
}

uint32_t WaitForSingleObject(uint64_t handle, uint32_t milliseconds) {
    if (handle >= FIRST && handle < FIRST + OBJECTS && objects[handle - FIRST].kind == PROCESS)
        // A process has ended when it is looked at a second time.
        return ++objects[handle - FIRST].looks >= 2 ? 0 : 258;
    object(handle, EVENT);
    for (int i = 0; i < OBJECTS; i++)
        if (objects[i].kind == SERVER && objects[i].pending != NOTHING && objects[i].overlapped->event == handle)
            return is_over(&objects[i]) ? 0 : 258;
    broken("a wait for no operation");
    return 0;
}

uint32_t ConnectNamedPipe(uint64_t handle, struct overlapped *pending) {
    struct object *pipe = object(handle, SERVER);
    if (pipe->pending != NOTHING) broken("an operation starts while another one goes on");
    object(pending->event, EVENT);
    // 'c': the wait for a client can't start. 'd': a client came before it.
    if (pipe->what == 'c') return fails(1);
    if (pipe->what == 'd') {
        pipe->has_client = 1;
        return fails(535);
    }
    pipe->pending = CONNECT;
    pipe->overlapped = pending;
    return fails(997);
}

uint32_t ReadFile(uint64_t handle, uint8_t *place, uint32_t bytes, uint32_t *count, struct overlapped *pending) {
    struct object *pipe = object(handle, SERVER);
    if (count) broken("an overlapped read asks for no count");
    if (pipe->pending != NOTHING) broken("a read starts while another operation goes on");
    // 'r': the read can't start.
    if (pipe->what == 'r') return fails(109);
    pipe->pending = READ;
    pipe->place = place;
    pipe->room = bytes;
    pipe->overlapped = pending;
    return pipe->head != pipe->tail ? 1 : fails(997);
}

uint32_t GetOverlappedResult(uint64_t handle, struct overlapped *pending, uint32_t *count, uint32_t wait) {
    struct object *pipe = object(handle, SERVER);
    if (wait != 1) broken("GetOverlappedResult waits");
    if (pipe->pending == NOTHING || pipe->overlapped != pending) broken("a wait for no operation");
    if (pipe->is_cancelled) {
        pipe->pending = NOTHING;
        pipe->is_cancelled = 0;
        return fails(995);
    }
    if (!is_over(pipe)) broken("a wait that never ends");
    enum pending was = pipe->pending;
    pipe->pending = NOTHING;
    if (was == CONNECT) {
        *count = 0;
        return 1;
    }
    // 'w': the read fails after it started.
    if (pipe->what == 'w' || pipe->head == pipe->tail) return fails(109);
    uint32_t given = (uint32_t)(pipe->tail - pipe->head);
    if (given > pipe->room) given = pipe->room;
    if (given > GIVEN_AT_ONCE) given = GIVEN_AT_ONCE;
    memcpy(pipe->place, pipe->queue + pipe->head, given);
    pipe->head += given;
    *count = given;
    return 1;
}

uint32_t CancelIoEx(uint64_t handle, struct overlapped *pending) {
    struct object *pipe = object(handle, SERVER);
    if (pipe->pending == NOTHING || pipe->overlapped != pending) return fails(1168);
    pipe->is_cancelled = 1;
    return 1;
}

uint32_t GetNamedPipeClientProcessId(uint64_t handle, uint32_t *id) {
    struct object *pipe = object(handle, SERVER);
    // 'i': Windows says no number.
    if (!pipe->has_client || pipe->what == 'i') return fails(1);
    *id = 77;
    return 1;
}

uint64_t CreateFileW(const struct text *name, uint32_t access, uint32_t share, uint64_t security, uint32_t disposition,
                     uint32_t flags, uint64_t template_file) {
    if (access != 0x40000000u || share || security || disposition != 3 || flags != 0x00110000u || template_file)
        broken("a pipe is opened for writing, and its server can't act in the client's name");
    for (int i = 0; i < OBJECTS; i++)
        if (objects[i].kind == SERVER && same_name(objects[i].name, name->units) && !objects[i].has_client) {
            int client = new_object(CLIENT);
            objects[client].pipe = i;
            objects[i].has_client = 1;
            return FIRST + client;
        }
    last_error = 2;
    return UINT64_MAX;
}

uint32_t WriteFile(uint64_t handle, const uint8_t *place, uint32_t bytes, uint32_t *count, uint64_t pending) {
    struct object *client = object(handle, CLIENT);
    if (pending) broken("the client writes without OVERLAPPED");
    struct object *pipe = &objects[client->pipe];
    *count = 0;
    if (pipe->kind != SERVER) return fails(232);
    // A call can take a part only, so that the loop is tried.
    uint32_t taken = bytes < TAKEN_AT_ONCE ? bytes : TAKEN_AT_ONCE;
    if (pipe->tail + taken > QUEUE) broken("the made-up pipe is full");
    memcpy(pipe->queue + pipe->tail, place, taken);
    pipe->tail += taken;
    *count = taken;
    return 1;
}

uint32_t GetNamedPipeServerProcessId(uint64_t handle, uint32_t *id) {
    struct object *client = object(handle, CLIENT);
    uint16_t what = objects[client->pipe].what;
    // 'j': Windows says no number. 'k': the server runs another program.
    if (what == 'j') return fails(1);
    *id = what == 'k' ? 99 : 88;
    return 1;
}

uint64_t OpenProcess(uint32_t access, uint32_t inherit, uint32_t id) {
    if (access != 0x1000 || inherit) broken("a process is opened only to ask for its name");
    int i = new_object(PROCESS);
    objects[i].id = id;
    return FIRST + i;
}

uint32_t QueryFullProcessImageNameW(uint64_t process, uint32_t flags, struct text *name, uint32_t *size) {
    if (flags || *size > 32768) broken("QueryFullProcessImageNameW gets the room that it has");
    uint32_t id = process == UINT64_MAX ? 88 : object(process, PROCESS)->id;
    const char *is = id == 88 ? "C:\\me.exe" : "C:\\other.exe";
    uint32_t length = (uint32_t)strlen(is);
    for (uint32_t i = 0; i <= length; i++) name->units[i] = (uint16_t)is[i];
    *size = length;
    return 1;
}

uint32_t ShellExecuteExW(struct info *info) {
    if (info->size != 112 || info->mask != 0x540 || info->window || info->directory || info->show) broken("a start of another shape");
    if (info->verb->units[0] != 'o') broken("the check starts with the verb `open`");
    // 'x': Windows starts nothing. 'n': it starts, and gives no process.
    if (info->file->units[0] == 'x') return fails(2);
    if (info->file->units[0] == 'n') return 1;
    if (info->file->units[0] != 'p' || info->parameters->units[0] != 'q') broken("the texts are not those that were given");
    int i = new_object(PROCESS);
    objects[i].id = 77;
    info->process = FIRST + i;
    return 1;
}

uint32_t CoInitializeEx(uint64_t reserved, uint32_t flags) {
    if (reserved) broken("CoInitializeEx takes no reserved value");
    return 0;
}

uint32_t GetProcessId(uint64_t process) { return object(process, PROCESS)->id; }

uint32_t GetExitCodeProcess(uint64_t process, uint32_t *code) {
    object(process, PROCESS);
    *code = 5;
    return 1;
}

uint32_t BCryptGenRandom(uint64_t algorithm, uint8_t *bytes, uint32_t length, uint32_t flags) {
    if (algorithm || length != 16 || flags != 2) broken("BCryptGenRandom is asked for the system's source");
    for (uint32_t i = 0; i < length; i++) bytes[i] = (uint8_t)(i + 1);
    return 0;
}
