#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAME 64
#define MAX_CMD  1024

typedef struct File {
    char name[MAX_NAME];
    unsigned char *data;
    size_t size;
    struct File *next;
} File;

static File *head = NULL;

/* ---------- Helpers ---------- */

File* find_file(const char *name) {
    File *cur = head;
    while (cur) {
        if (strcmp(cur->name, name) == 0) return cur;
        cur = cur->next;
    }
    return NULL;
}

void list_files() {
    if (!head) {
        printf("No files.\n");
        return;
    }
    printf("Files:\n");
    File *cur = head;
    while (cur) {
        printf("- %s (%zu bytes)\n", cur->name, cur->size);
        cur = cur->next;
    }
}

void free_file(File *f) {
    if (!f) return;
    free(f->data);
    f->data = NULL;
    f->size = 0;
}

/* ---------- Commands ---------- */

void create_file(const char *name) {
    if (find_file(name)) {
        printf("File already exists: %s\n", name);
        return;
    }
    File *f = (File*)malloc(sizeof(File));
    if (!f) { perror("malloc"); return; }

    strncpy(f->name, name, MAX_NAME - 1);
    f->name[MAX_NAME - 1] = '\0';
    f->data = NULL;
    f->size = 0;
    f->next = head;
    head = f;

    printf("Created file: %s\n", name);
}

void write_file(const char *name, const char *text) {
    File *f = find_file(name);
    if (!f) {
        printf("File not found: %s\n", name);
        return;
    }
    free_file(f);

    size_t len = strlen(text);
    f->data = (unsigned char*)malloc(len + 1);
    if (!f->data) { perror("malloc"); return; }

    memcpy(f->data, text, len + 1);
    f->size = len;

    printf("Wrote %zu bytes to %s\n", len, name);
}

void append_file(const char *name, const char *text) {
    File *f = find_file(name);
    if (!f) {
        printf("File not found: %s\n", name);
        return;
    }

    size_t add_len = strlen(text);
    unsigned char *new_buf = (unsigned char*)realloc(f->data, f->size + add_len + 1);
    if (!new_buf) { perror("realloc"); return; }

    f->data = new_buf;
    memcpy(f->data + f->size, text, add_len + 1);
    f->size += add_len;

    printf("Appended %zu bytes to %s\n", add_len, name);
}

void read_file(const char *name) {
    File *f = find_file(name);
    if (!f) {
        printf("File not found: %s\n", name);
        return;
    }
    if (f->size == 0 || !f->data) {
        printf("(empty file)\n");
        return;
    }
    printf("Content of %s:\n%s\n", name, f->data);
}

void delete_file_cmd(const char *name) {
    File *cur = head, *prev = NULL;
    while (cur) {
        if (strcmp(cur->name, name) == 0) {
            if (prev) prev->next = cur->next;
            else head = cur->next;

            free_file(cur);
            free(cur);

            printf("Deleted file: %s\n", name);
            return;
        }
        prev = cur;
        cur = cur->next;
    }
    printf("File not found: %s\n", name);
}

/* ---------- Persistence ---------- */
/*
Binary format:
[uint32 count]
repeat count:
  [uint32 name_len][name bytes]
  [uint64 size][data bytes]
*/

int save_fs(const char *path) {
    FILE *fp = fopen(path, "wb");
    if (!fp) { perror("fopen"); return 0; }

    // count files
    unsigned int count = 0;
    for (File *c = head; c; c = c->next) count++;

    fwrite(&count, sizeof(count), 1, fp);

    for (File *c = head; c; c = c->next) {
        unsigned int name_len = (unsigned int)strlen(c->name);
        fwrite(&name_len, sizeof(name_len), 1, fp);
        fwrite(c->name, 1, name_len, fp);

        unsigned long long size64 = (unsigned long long)c->size;
        fwrite(&size64, sizeof(size64), 1, fp);
        if (c->size > 0 && c->data) {
            fwrite(c->data, 1, c->size, fp);
        }
    }

    fclose(fp);
    printf("Saved %u files to %s\n", count, path);
    return 1;
}

void clear_fs() {
    File *cur = head;
    while (cur) {
        File *next = cur->next;
        free_file(cur);
        free(cur);
        cur = next;
    }
    head = NULL;
}

int load_fs(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) { perror("fopen"); return 0; }

    clear_fs();

    unsigned int count = 0;
    if (fread(&count, sizeof(count), 1, fp) != 1) {
        printf("Corrupted file.\n");
        fclose(fp);
        return 0;
    }

    for (unsigned int i = 0; i < count; i++) {
        unsigned int name_len;
        if (fread(&name_len, sizeof(name_len), 1, fp) != 1 || name_len >= MAX_NAME) {
            printf("Corrupted name.\n");
            fclose(fp);
            clear_fs();
            return 0;
        }

        char name_buf[MAX_NAME];
        if (fread(name_buf, 1, name_len, fp) != name_len) {
            printf("Corrupted name bytes.\n");
            fclose(fp);
            clear_fs();
            return 0;
        }
        name_buf[name_len] = '\0';

        unsigned long long size64;
        if (fread(&size64, sizeof(size64), 1, fp) != 1) {
            printf("Corrupted size.\n");
            fclose(fp);
            clear_fs();
            return 0;
        }

        create_file(name_buf);
        File *f = find_file(name_buf);

        if (size64 > 0) {
            f->data = (unsigned char*)malloc((size_t)size64 + 1);
            if (!f->data) { perror("malloc"); fclose(fp); clear_fs(); return 0; }

            if (fread(f->data, 1, (size_t)size64, fp) != size64) {
                printf("Corrupted data bytes.\n");
                fclose(fp);
                clear_fs();
                return 0;
            }
            f->data[size64] = '\0';
            f->size = (size_t)size64;
        }
    }

    fclose(fp);
    printf("Loaded %u files from %s\n", count, path);
    return 1;
}

/* ---------- REPL ---------- */

void print_help() {
    printf("Commands:\n");
    printf("  create <name>\n");
    printf("  write <name> <text>\n");
    printf("  append <name> <text>\n");
    printf("  read <name>\n");
    printf("  delete <name>\n");
    printf("  list\n");
    printf("  save <path>\n");
    printf("  load <path>\n");
    printf("  help\n");
    printf("  exit\n");
}

int main() {
    char line[MAX_CMD];

    printf("=== In-Memory File System Simulator (C) ===\n");
    print_help();

    while (1) {
        printf("\nfs> ");
        if (!fgets(line, sizeof(line), stdin)) break;

        // remove trailing newline
        line[strcspn(line, "\n")] = 0;

        if (strncmp(line, "create ", 7) == 0) {
            create_file(line + 7);

        } else if (strncmp(line, "write ", 6) == 0) {
            char *rest = line + 6;
            char *name = strtok(rest, " ");
            char *text = strtok(NULL, "");
            if (!name || !text) printf("Usage: write <name> <text>\n");
            else write_file(name, text);

        } else if (strncmp(line, "append ", 7) == 0) {
            char *rest = line + 7;
            char *name = strtok(rest, " ");
            char *text = strtok(NULL, "");
            if (!name || !text) printf("Usage: append <name> <text>\n");
            else append_file(name, text);

        } else if (strncmp(line, "read ", 5) == 0) {
            read_file(line + 5);

        } else if (strncmp(line, "delete ", 7) == 0) {
            delete_file_cmd(line + 7);

        } else if (strcmp(line, "list") == 0) {
            list_files();

        } else if (strncmp(line, "save ", 5) == 0) {
            save_fs(line + 5);

        } else if (strncmp(line, "load ", 5) == 0) {
            load_fs(line + 5);

        } else if (strcmp(line, "help") == 0) {
            print_help();

        } else if (strcmp(line, "exit") == 0) {
            break;

        } else if (line[0] == '\0') {
            continue;

        } else {
            printf("Unknown command. Type help.\n");
        }
    }

    clear_fs();
    printf("Bye!\n");
    return 0;
}
