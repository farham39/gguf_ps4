/* gpu_runtime.h - low-level PS4 GCN/GnmDriver compute runtime (phase 2).
 *
 * The runtime owns the GPU-visible direct-memory pool, builds PM4 command
 * buffers for compute dispatches, loads the precompiled GCN kernel and
 * submits work through libSceGnmDriver.  On builds without PS4LLM_HAVE_GPU
 * (host tests) every entry point is a harmless stub.
 *
 * Phase 2 wires the runtime + a built-in compute self-test kernel so the
 * console can validate GPU execution independently of the model code.
 */
#ifndef PS4LLM_GPU_RUNTIME_H
#define PS4LLM_GPU_RUNTIME_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int      available;        /* runtime compiled in (PS4LLM_HAVE_GPU) */
    int      initialized;      /* direct-memory pool mapped + init state ready */
    int      selftest_ran;
    int      selftest_passed;
    int      last_error_code;  /* sceGnm error / errno-like code, 0 = none */
    uint64_t pool_bytes;
    uint64_t pool_used;
    char     last_error[192];
} gpu_runtime_info;

/* 1 when this build contains the PS4 GCN runtime. */
int gpu_runtime_available(void);

/* Run the built-in compute self-test (vector a + b*scale on the GPU and
 * verify the results on the CPU over two submissions).  Returns 0 on
 * success, -1 on failure (reason in detail / gpu_runtime_status()).
 * Lazy-initialises the runtime on first use.  Safe to call again. */
int gpu_runtime_selftest(char *detail, size_t detailsz);

/* Copy the runtime state (safe on all builds). */
void gpu_runtime_info_get(gpu_runtime_info *out);

/* One-line cached status for /health and logs; never initialises the GPU. */
const char *gpu_runtime_status(void);

/* Release the GPU direct-memory pool (used by /api/gpu/release and shutdown). */
void gpu_runtime_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif
