/* gpu_engine.h - PS4 GCN/GnmDriver GPU backend (phase 2: runtime + planner).
 *
 * Phase 2 wires the low-level GPU runtime (GPU-visible direct memory,
 * hand-built PM4 command buffers via libSceGnmDriver, precompiled GCN
 * bring-up kernel + compute self-test) and the GGUF capability planner.
 * The transformer kernel set is phase 3, so model loading still falls back
 * to llama.cpp on the CPU unless engine=gpu is explicitly requested.
 */
#ifndef PS4LLM_GPU_ENGINE_H
#define PS4LLM_GPU_ENGINE_H

#include "engine.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GPU_ENGINE_NAME "gcn-gpu"

typedef struct gpu_engine gpu_engine;

/* 1 when the GPU backend is compiled in and the console can use it. */
int gpu_engine_available(void);

/* Human-readable status for /health and logs. */
const char *gpu_engine_status(void);

/* Run the built-in GPU compute self-test (2 submissions, CPU verification).
 * Returns 0 on success, -1 on failure; detail receives a short message. */
int gpu_engine_selftest(char *detail, size_t detailsz);

/* 1 when this GGUF can be executed by the current GPU kernel set
 * (architecture, tensor shapes, quantization, direct-memory budget). */
int gpu_engine_supports_model(const char *model_path);

gpu_engine *gpu_engine_load(const engine_config *cfg);
void        gpu_engine_free(gpu_engine *e);
const char *gpu_engine_model_name(const gpu_engine *e);
int         gpu_engine_chat(gpu_engine *e, const chat_msg *msgs, int n_msgs,
                            const engine_params *p, engine_token_cb cb, void *ud,
                            int *out_prompt_tokens, int *out_completion_tokens);
const char *gpu_engine_last_error(void);

#ifdef __cplusplus
}
#endif

#endif
