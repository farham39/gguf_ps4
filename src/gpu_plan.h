/* gpu_plan.h - GPU capability planner for GGUF models (phase 2).
 *
 * The planner is deliberately separate from the runtime and from the
 * kernel set: it reads the GGUF directory, checks architecture, tensor
 * shapes/types and memory budget, and explains why a model is or is not
 * runnable on the GPU.  Phase 2 ships the planner + compute runtime
 * self-test; the transformer kernel set is registered here in phase 3.
 */
#ifndef PS4LLM_GPU_PLAN_H
#define PS4LLM_GPU_PLAN_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int      supported;        /* 1 only when a complete kernel set can run it */
    int      inspected;        /* 1 when the GGUF directory was parsed */
    char     arch[64];
    char     quant[32];
    int      file_type;
    int      n_layers;
    int      n_embd;
    int      n_heads;
    int      n_kv_heads;
    int      n_vocab;
    uint64_t n_tensors;
    uint64_t weight_bytes;     /* known tensor payload bytes */
    uint64_t kv_cache_bytes;   /* estimated KV cache for n_ctx (F16) */
    uint64_t total_bytes;      /* weights + KV estimate + runtime scratch */
    int      unknown_tensors;  /* tensors with an unknown type/shape */
    char     reason[256];      /* human-readable decision / blocker */
} gpu_model_plan;

/* Inspect model_path and fill out.  n_ctx is the desired context size
 * (<= 0 uses the model's training context, capped at 4096).
 * Returns 0 when the file was readable (out->supported tells the verdict),
 * -1 when the file could not be inspected. */
int gpu_plan_evaluate(const char *model_path, int n_ctx, gpu_model_plan *out);

/* Short description of the compiled GPU kernel set (for logs / UI). */
const char *gpu_plan_kernel_set(void);

#ifdef __cplusplus
}
#endif

#endif
