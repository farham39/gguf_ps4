#include "gguf.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>

#define GGUF_MAGIC 0x46554747u

enum {
    GGUF_T_UINT8 = 0, GGUF_T_INT8, GGUF_T_UINT16, GGUF_T_INT16,
    GGUF_T_UINT32, GGUF_T_INT32, GGUF_T_FLOAT32, GGUF_T_BOOL,
    GGUF_T_STRING, GGUF_T_ARRAY, GGUF_T_UINT64, GGUF_T_INT64, GGUF_T_FLOAT64
};

static int rd(void *dst, size_t sz, FILE *f) { return fread(dst, 1, sz, f) == sz; }

static int skip_n(uint64_t n, FILE *f)
{
    unsigned char tmp[256];
    while (n > 0) {
        size_t chunk = n > sizeof(tmp) ? sizeof(tmp) : (size_t)n;
        if (!rd(tmp, chunk, f)) return 0;
        n -= chunk;
    }
    return 1;
}

/* fixed size of a scalar gguf value, 0 = variable (string/array) */
static int scalar_size(uint32_t t)
{
    switch (t) {
    case GGUF_T_UINT8: case GGUF_T_INT8: case GGUF_T_BOOL: return 1;
    case GGUF_T_UINT16: case GGUF_T_INT16: return 2;
    case GGUF_T_UINT32: case GGUF_T_INT32: case GGUF_T_FLOAT32: return 4;
    case GGUF_T_UINT64: case GGUF_T_INT64: case GGUF_T_FLOAT64: return 8;
    default: return 0;
    }
}

static int read_string(FILE *f, char *out, size_t outsz)
{
    uint64_t len = 0;
    if (!rd(&len, 8, f)) return 0;
    if (!out) return skip_n(len, f);            /* skip without a limit */
    if (len > (1ull << 20)) return 0;           /* sanity for real values */
    {
        size_t keep = (size_t)len < outsz - 1 ? (size_t)len : outsz - 1;
        if (keep > 0 && fread(out, 1, keep, f) != keep) return 0;
        out[keep] = '\0';
        if (keep < (size_t)len && !skip_n(len - keep, f)) return 0;
    }
    return 1;
}

static int skip_value(uint32_t type, FILE *f)
{
    int sz = scalar_size(type);
    if (sz > 0) return skip_n((uint64_t)sz, f);
    if (type == GGUF_T_STRING) return read_string(f, NULL, 0);
    if (type == GGUF_T_ARRAY) {
        uint32_t etype = 0;
        uint64_t count = 0;
        if (!rd(&etype, 4, f) || !rd(&count, 8, f)) return 0;
        int esz = scalar_size(etype);
        if (esz > 0) return skip_n((uint64_t)esz * count, f);
        for (uint64_t i = 0; i < count; i++)
            if (!skip_value(etype, f)) return 0;
        return 1;
    }
    return 0;
}

int gguf_probe(const char *path, gguf_info *out)
{
    if (!out) return -1;
    memset(out, 0, sizeof(*out));
    out->file_type = -1;

    FILE *f = fopen(path, "rb");
    if (!f) return -1;

    uint32_t magic = 0, version = 0;
    uint64_t n_tensors = 0, n_kv = 0;
    if (!rd(&magic, 4, f) || magic != GGUF_MAGIC) { fclose(f); return -1; }
    if (!rd(&version, 4, f) || version < 2 || version > 3) { fclose(f); return -1; }
    if (!rd(&n_tensors, 8, f) || !rd(&n_kv, 8, f)) { fclose(f); return -1; }
    if (n_kv > 100000) { fclose(f); return -1; }

    out->n_tensors = (long)n_tensors;

    for (uint64_t i = 0; i < n_kv; i++) {
        char key[256];
        if (!read_string(f, key, sizeof(key))) { fclose(f); return -1; }
        uint32_t vtype = 0;
        if (!rd(&vtype, 4, f)) { fclose(f); return -1; }

        if (vtype == GGUF_T_STRING &&
            (strcmp(key, "general.name") == 0 || strcmp(key, "general.architecture") == 0)) {
            char val[192];
            if (!read_string(f, val, sizeof(val))) { fclose(f); return -1; }
            if (strcmp(key, "general.name") == 0) {
                snprintf(out->name, sizeof(out->name), "%s", val);
            } else {
                snprintf(out->arch, sizeof(out->arch), "%s", val);
            }
            continue;
        }
        if (vtype == GGUF_T_UINT32 && strcmp(key, "general.file_type") == 0) {
            uint32_t v = 0;
            if (!rd(&v, 4, f)) { fclose(f); return -1; }
            out->file_type = (int)v;
            continue;
        }
        if (!skip_value(vtype, f)) { fclose(f); return -1; }
    }

    fclose(f);
    out->ok = 1;
    return 0;
}

const char *ps4llm_quant_name(int file_type)
{
    switch (file_type) {
    case 0:  return "F32";
    case 1:  return "F16";
    case 2:  return "Q4_0";
    case 3:  return "Q4_1";
    case 7:  return "Q8_0";
    case 8:  return "Q5_0";
    case 9:  return "Q5_1";
    case 10: return "Q2_K";
    case 11: return "Q3_K_S";
    case 12: return "Q3_K_M";
    case 13: return "Q3_K_L";
    case 14: return "Q4_K_S";
    case 15: return "Q4_K_M";
    case 16: return "Q5_K_S";
    case 17: return "Q5_K_M";
    case 18: return "Q6_K";
    default: return "GGUF";
    }
}

static int has_entry(model_entry *list, int n, const char *path)
{
    for (int i = 0; i < n; i++)
        if (strcmp(list[i].path, path) == 0) return 1;
    return 0;
}

static int cmp_entry(const void *a, const void *b)
{
    const model_entry *x = (const model_entry *)a;
    const model_entry *y = (const model_entry *)b;
    return strcmp(x->name, y->name);
}

int models_scan(const char *const *dirs, int ndirs, model_entry *out, int max)
{
    int n = 0;
    for (int d = 0; d < ndirs && n < max; d++) {
        const char *dir = dirs[d];
        if (!dir || !util_is_dir(dir)) continue;
        DIR *dh = opendir(dir);
        if (!dh) continue;
        struct dirent *de;
        while ((de = readdir(dh)) != NULL && n < max) {
            if (de->d_name[0] == '.') continue;
            if (!util_ends_with_ci(de->d_name, ".gguf")) continue;

            char path[1024];
            size_t dl = strlen(dir);
            int need_sep = (dl > 0 && dir[dl - 1] != '/' && dir[dl - 1] != '\\');
            snprintf(path, sizeof(path), "%s%s%s", dir, need_sep ? "/" : "", de->d_name);
            if (has_entry(out, n, path)) continue;

            model_entry *e = &out[n];
            memset(e, 0, sizeof(*e));
            snprintf(e->path, sizeof(e->path), "%s", path);
            e->size = util_file_size(path);
            e->file_type = -1;

            gguf_info gi;
            if (gguf_probe(path, &gi) == 0) {
                snprintf(e->arch, sizeof(e->arch), "%s", gi.arch);
                e->file_type = gi.file_type;
                if (gi.name[0]) {
                    snprintf(e->name, sizeof(e->name), "%s", gi.name);
                }
                /* keep the file name if the metadata name is useless */
                if (!e->name[0] || strcmp(e->name, "unknown") == 0) {
                    util_basename(path, e->name, sizeof(e->name));
                }
            } else {
                util_basename(path, e->name, sizeof(e->name));
            }
            n++;
        }
        closedir(dh);
    }
    if (n > 1) qsort(out, (size_t)n, sizeof(model_entry), cmp_entry);
    return n;
}
