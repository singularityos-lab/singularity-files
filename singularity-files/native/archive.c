#define _GNU_SOURCE
#include <archive.h>
#include <archive_entry.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define CHUNK 65536

typedef void (*ask_fn)(void *reader, void *data);
typedef void (*release_fn)(void *data);

typedef struct {
    struct archive *archive;
    struct archive_entry *entry;
    char **paths;
    int *fds;
    int64_t *starts;
    int count;
    int64_t total;
    int64_t offset;
    ask_fn ask;
    void *ask_data;
    release_fn ask_release;
    char *answer;
    uint8_t block[CHUNK];
    uint8_t chunk[CHUNK];
} files_reader;

typedef struct {
    struct archive *archive;
    char *base;
    int64_t volume_size;
    int64_t written;
    int fd;
    int input;
    int outputs;
    int failed;
    uint8_t chunk[CHUNK];
} files_writer;

static la_ssize_t volume_read(struct archive *a, void *data, const void **out) {
    files_reader *r = data;
    (void)a;
    *out = r->block;
    if (r->offset >= r->total) return 0;
    int i = r->count - 1;
    while (i > 0 && r->starts[i] > r->offset) i--;
    int64_t end = i + 1 < r->count ? r->starts[i + 1] : r->total;
    int64_t want = end - r->offset;
    if (want > CHUNK) want = CHUNK;
    ssize_t got = pread(r->fds[i], r->block, (size_t)want, (off_t)(r->offset - r->starts[i]));
    if (got < 0) return -1;
    r->offset += got;
    return got;
}

static int64_t volume_move(files_reader *r, int64_t request, int whence) {
    int64_t target = whence == SEEK_SET ? request : whence == SEEK_CUR ? r->offset + request : r->total + request;
    if (target < 0) return ARCHIVE_FATAL;
    r->offset = target < r->total ? target : r->total;
    return r->offset;
}

static la_int64_t volume_skip(struct archive *a, void *data, la_int64_t request) {
    files_reader *r = data;
    int64_t before = r->offset;
    (void)a;
    volume_move(r, request, SEEK_CUR);
    return r->offset - before;
}

static la_int64_t volume_seek(struct archive *a, void *data, la_int64_t request, int whence) {
    (void)a;
    return volume_move(data, request, whence);
}

static const char *passphrase(struct archive *a, void *data) {
    files_reader *r = data;
    (void)a;
    free(r->answer);
    r->answer = NULL;
    if (r->ask != NULL) r->ask(r, r->ask_data);
    return r->answer;
}

void *files_reader_new(int raw) {
    files_reader *r = calloc(1, sizeof *r);
    if (r == NULL) return NULL;
    r->archive = archive_read_new();
    archive_read_support_filter_all(r->archive);
    archive_read_support_format_all(r->archive);
    if (raw) archive_read_support_format_raw(r->archive);
    return r;
}

void files_reader_free(void *handle) {
    files_reader *r = handle;
    if (r == NULL) return;
    archive_read_free(r->archive);
    for (int i = 0; i < r->count; i++) {
        if (r->fds[i] >= 0) close(r->fds[i]);
        free(r->paths[i]);
    }
    free(r->paths);
    free(r->fds);
    free(r->starts);
    free(r->answer);
    if (r->ask_release != NULL) r->ask_release(r->ask_data);
    free(r);
}

void files_reader_passphrase(void *handle, const char *value) {
    archive_read_add_passphrase(((files_reader *)handle)->archive, value);
}

void files_reader_ask(void *handle, void *ask, void *data, void *release) {
    files_reader *r = handle;
    memcpy(&r->ask, &ask, sizeof(ask));
    r->ask_data = data;
    memcpy(&r->ask_release, &release, sizeof(release));
    archive_read_set_passphrase_callback(r->archive, r, passphrase);
}

void files_reader_answer(void *handle, const char *value) {
    files_reader *r = handle;
    free(r->answer);
    r->answer = strdup(value);
}

int files_reader_volume(void *handle, const char *path) {
    files_reader *r = handle;
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    struct stat st;
    if (fd < 0) return 0;
    if (fstat(fd, &st) != 0) {
        close(fd);
        return 0;
    }
    size_t n = (size_t)r->count + 1;
    char **paths = realloc(r->paths, n * sizeof *paths);
    if (paths != NULL) r->paths = paths;
    int *fds = realloc(r->fds, n * sizeof *fds);
    if (fds != NULL) r->fds = fds;
    int64_t *starts = realloc(r->starts, n * sizeof *starts);
    if (starts != NULL) r->starts = starts;
    char *copy = strdup(path);
    if (paths == NULL || fds == NULL || starts == NULL || copy == NULL) {
        free(copy);
        close(fd);
        return 0;
    }
    r->paths[r->count] = copy;
    r->fds[r->count] = fd;
    r->starts[r->count] = r->total;
    r->total += (int64_t)st.st_size;
    r->count++;
    return 1;
}

int files_reader_open(void *handle) {
    files_reader *r = handle;
    if (r->count == 1) return archive_read_open_filename(r->archive, r->paths[0], CHUNK);
    archive_read_set_seek_callback(r->archive, volume_seek);
    return archive_read_open2(r->archive, r, NULL, volume_read, volume_skip, NULL);
}

int files_reader_next(void *handle) {
    files_reader *r = handle;
    return archive_read_next_header(r->archive, &r->entry);
}

void files_reader_skip(void *handle) { archive_read_data_skip(((files_reader *)handle)->archive); }

const char *files_reader_error(void *handle) { return archive_error_string(((files_reader *)handle)->archive); }

const char *files_reader_format(void *handle) { return archive_format_name(((files_reader *)handle)->archive); }

const char *files_reader_filter(void *handle) {
    struct archive *a = ((files_reader *)handle)->archive;
    return archive_filter_count(a) > 1 ? archive_filter_name(a, 0) : NULL;
}

int files_reader_encrypted(void *handle) {
    return archive_read_has_encrypted_entries(((files_reader *)handle)->archive) > 0;
}

int64_t files_reader_position(void *handle) { return archive_filter_bytes(((files_reader *)handle)->archive, -1); }

int files_reader_close(void *handle) { return archive_read_close(((files_reader *)handle)->archive); }

const char *files_entry_path(void *handle) { return archive_entry_pathname(((files_reader *)handle)->entry); }

const char *files_entry_symlink(void *handle) { return archive_entry_symlink(((files_reader *)handle)->entry); }

const char *files_entry_hardlink(void *handle) { return archive_entry_hardlink(((files_reader *)handle)->entry); }

void files_entry_set_path(void *handle, const char *path) {
    archive_entry_set_pathname(((files_reader *)handle)->entry, path);
}

void files_entry_set_hardlink(void *handle, const char *path) {
    archive_entry_set_hardlink(((files_reader *)handle)->entry, path);
}

int files_entry_kind(void *handle) {
    unsigned type = archive_entry_filetype(((files_reader *)handle)->entry);
    return type == AE_IFDIR ? 1 : type == AE_IFLNK ? 2 : 0;
}

int64_t files_entry_size(void *handle) {
    struct archive_entry *e = ((files_reader *)handle)->entry;
    return archive_entry_size_is_set(e) ? archive_entry_size(e) : 0;
}

int64_t files_entry_mtime(void *handle) { return archive_entry_mtime(((files_reader *)handle)->entry); }

int files_entry_encrypted(void *handle) { return archive_entry_is_encrypted(((files_reader *)handle)->entry) != 0; }

void *files_disk_new(void) {
    struct archive *disk = archive_write_disk_new();
    if (disk != NULL) {
        archive_write_disk_set_options(disk, ARCHIVE_EXTRACT_TIME | ARCHIVE_EXTRACT_PERM |
            ARCHIVE_EXTRACT_SECURE_SYMLINKS | ARCHIVE_EXTRACT_SECURE_NODOTDOT);
    }
    return disk;
}

int files_disk_header(void *disk, void *handle) { return archive_write_header(disk, ((files_reader *)handle)->entry); }

int64_t files_disk_copy(void *disk, void *handle) {
    files_reader *r = handle;
    la_ssize_t got = archive_read_data(r->archive, r->chunk, CHUNK);
    if (got <= 0) return got == 0 ? 0 : -1;
    return archive_write_data(disk, r->chunk, (size_t)got) < 0 ? -2 : got;
}

void files_disk_finish(void *disk) { archive_write_finish_entry(disk); }

const char *files_disk_error(void *disk) { return archive_error_string(disk); }

void files_disk_free(void *disk) { archive_write_free(disk); }

static void part_close(files_writer *w) {
    if (w->fd >= 0) close(w->fd);
    w->fd = -1;
}

static la_ssize_t split_write(struct archive *a, void *data, const void *buffer, size_t length) {
    files_writer *w = data;
    size_t offset = 0;
    (void)a;
    while (offset < length) {
        if (w->fd < 0 || w->written >= w->volume_size) {
            size_t room = strlen(w->base) + 16;
            char *name = malloc(room);
            part_close(w);
            if (name != NULL) {
                snprintf(name, room, "%s.%03d", w->base, w->outputs + 1);
                w->fd = open(name, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
                free(name);
            }
            if (w->fd < 0) {
                w->failed = 1;
                return -1;
            }
            w->outputs++;
            w->written = 0;
        }
        size_t space = (size_t)(w->volume_size - w->written);
        size_t part = length - offset < space ? length - offset : space;
        if (write(w->fd, (const uint8_t *)buffer + offset, part) != (ssize_t)part) {
            w->failed = 1;
            return -1;
        }
        w->written += (int64_t)part;
        offset += part;
    }
    return (la_ssize_t)length;
}

static int split_close(struct archive *a, void *data) {
    (void)a;
    part_close(data);
    return ARCHIVE_OK;
}

void *files_writer_new(void) {
    files_writer *w = calloc(1, sizeof *w);
    if (w == NULL) return NULL;
    w->archive = archive_write_new();
    w->fd = -1;
    w->input = -1;
    return w;
}

void files_writer_free(void *handle) {
    files_writer *w = handle;
    if (w == NULL) return;
    archive_write_free(w->archive);
    part_close(w);
    if (w->input >= 0) close(w->input);
    free(w->base);
    free(w);
}

int files_writer_format(void *handle, const char *name) {
    return archive_write_set_format_by_name(((files_writer *)handle)->archive, name);
}

int files_writer_filter(void *handle, const char *name) {
    return archive_write_add_filter_by_name(((files_writer *)handle)->archive, name);
}

int files_writer_options(void *handle, const char *options) {
    return archive_write_set_options(((files_writer *)handle)->archive, options);
}

void files_writer_passphrase(void *handle, const char *value) {
    archive_write_set_passphrase(((files_writer *)handle)->archive, value);
}

int files_writer_open(void *handle, const char *path, int64_t volume_size) {
    files_writer *w = handle;
    if (volume_size <= 0) return archive_write_open_filename(w->archive, path);
    w->base = strdup(path);
    w->volume_size = volume_size;
    if (w->base == NULL) return ARCHIVE_FATAL;
    return archive_write_open2(w->archive, w, NULL, split_write, split_close, NULL);
}

int files_writer_entry(void *handle, const char *path, int kind, const char *target, int64_t size, int64_t mtime, uint32_t perm) {
    files_writer *w = handle;
    struct archive_entry *e = archive_entry_new();
    if (e == NULL) return ARCHIVE_FATAL;
    archive_entry_set_pathname(e, path);
    archive_entry_set_filetype(e, kind == 1 ? AE_IFDIR : kind == 2 ? AE_IFLNK : AE_IFREG);
    if (kind == 2) archive_entry_set_symlink(e, target);
    archive_entry_set_size(e, size);
    archive_entry_set_mtime(e, mtime, 0);
    archive_entry_set_perm(e, perm);
    int status = archive_write_header(w->archive, e);
    archive_entry_free(e);
    return status;
}

int files_writer_input(void *handle, const char *path) {
    files_writer *w = handle;
    if (w->input >= 0) close(w->input);
    w->input = open(path, O_RDONLY | O_CLOEXEC);
    return w->input >= 0;
}

int64_t files_writer_copy(void *handle) {
    files_writer *w = handle;
    ssize_t got = read(w->input, w->chunk, CHUNK);
    if (got <= 0) return 0;
    return archive_write_data(w->archive, w->chunk, (size_t)got) < 0 ? -1 : got;
}

int files_writer_text(void *handle, const char *text, int64_t size) {
    return archive_write_data(((files_writer *)handle)->archive, text, (size_t)size) >= 0;
}

void files_writer_finish(void *handle) {
    files_writer *w = handle;
    if (w->input >= 0) close(w->input);
    w->input = -1;
    archive_write_finish_entry(w->archive);
}

int files_writer_close(void *handle) { return archive_write_close(((files_writer *)handle)->archive); }

int files_writer_failed(void *handle) { return ((files_writer *)handle)->failed; }

int files_writer_outputs(void *handle) { return ((files_writer *)handle)->outputs; }

const char *files_writer_error(void *handle) { return archive_error_string(((files_writer *)handle)->archive); }
