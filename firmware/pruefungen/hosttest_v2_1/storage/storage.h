#pragma once
/* Platzhalter fuer den PC-Test: Dateien ueber stdio */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#define RECORD_STORAGE "storage"
typedef struct { int d; } Storage;
typedef struct { FILE* f; } File;
typedef enum { FSAM_READ = 1 } FS_AccessMode;
typedef enum { FSOM_OPEN_EXISTING = 1 } FS_OpenMode;
static File* storage_file_alloc(Storage* s) { (void)s; return (File*)calloc(1, sizeof(File)); }
static void storage_file_free(File* f) { free(f); }
static bool storage_file_open(File* f, const char* p, FS_AccessMode a, FS_OpenMode m) { (void)a; (void)m; f->f = fopen(p, "rb"); return f->f != NULL; }
static bool storage_file_close(File* f) { if(f->f) fclose(f->f); f->f = NULL; return true; }
static uint16_t storage_file_read(File* f, void* b, uint16_t n) { return f->f ? (uint16_t)fread(b, 1, n, f->f) : 0; }
static uint64_t storage_file_tell(File* f) { return f->f ? (uint64_t)ftell(f->f) : 0; }
static bool storage_file_seek(File* f, uint32_t off, bool from_start) { return f->f && fseek(f->f, (long)off, from_start ? SEEK_SET : SEEK_CUR) == 0; }
