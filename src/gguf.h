/* gguf.h - GGUF metadata probe + model directory scanner */
#ifndef PS4LLM_GGUF_H
#define PS4LLM_GGUF_H

#include <stdint.h>

typedef struct {
    char   name[160];
    char   arch[64];
    int    file_type;      /* ggml quantization id, -1 unknown */
    long   n_tensors;
    int    ok;
} gguf_info;

typedef struct {
    char path[1024];
    char name[160];
    char arch[64];
    long size;
    int  file_type;   /* ggml quantization id, -1 unknown */
} model_entry;

/* Reads the GGUF header only (fast, does not load tensors). */
int gguf_probe(const char *path, gguf_info *out);

/* Scans every dir for *.gguf files, de-duplicates, sorts by name.
   Returns the number of entries written (<= max). */
int models_scan(const char *const *dirs, int ndirs, model_entry *out, int max);

/* Human readable quant name from ggml file type id (e.g. "Q4_K_M"). */
const char *ps4llm_quant_name(int file_type);

#endif
