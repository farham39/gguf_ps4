/*
 * gpu_engine.c - PS4 GCN/GnmDriver GPU backend.
 *
 * Phase 1 added the selection interface; phase 2 wires the low-level GCN
 * runtime (gpu_runtime.c: direct memory + PM4 compute submits + a built-in
 * compute self-test kernel) and the GGUF capability planner (gpu_plan.c:
 * reads the GGUF metadata/tensor directory and explains whether the model
 * fits the current GPU kernel set).
 *
 * The transformer kernel set is not implemented yet (phase 3), so
 * gpu_engine_supports_model() currently always reports "no" with a detailed
 * reason; engine=auto keeps using llama.cpp on the CPU exactly as before and
 * engine=gpu fails with that reason instead of silently falling back.
 */
#include "gpu_engine.h"
#include "gpu_plan.h"
#include "gpu_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char g_gpu_err[512] = "GPU backend has not been probed yet";

int gpu_engine_available(void)
{
    return gpu_runtime_available();
}

const char *gpu_engine_status(void)
{
    return gpu_runtime_status();
}

int gpu_engine_selftest(char *detail, size_t detailsz)
{
    if (!gpu_engine_available()) {
        if (detail && detailsz)
            snprintf(detail, detailsz, "GPU backend is not compiled into this build (%s)",
                     gpu_runtime_status());
        snprintf(g_gpu_err, sizeof(g_gpu_err), "GPU backend is not compiled into this build");
        return -1;
    }
    g_gpu_err[0] = '\0';
    int rc = gpu_runtime_selftest(detail, detailsz);
    if (rc != 0) snprintf(g_gpu_err, sizeof(g_gpu_err), "%s", detail ? detail : gpu_runtime_status());
    return rc;
}

int gpu_engine_supports_model(const char *model_path)
{
    if (!model_path || !model_path[0]) {
        snprintf(g_gpu_err, sizeof(g_gpu_err), "no model path");
        return 0;
    }
    if (!gpu_engine_available()) {
        snprintf(g_gpu_err, sizeof(g_gpu_err),
                 "GPU backend is not built into this version (%s); use engine=auto or engine=cpu",
                 gpu_engine_status());
        return 0;
    }

    gpu_model_plan plan;
    if (gpu_plan_evaluate(model_path, 0, &plan) != 0) {
        snprintf(g_gpu_err, sizeof(g_gpu_err), "cannot run on GPU: %s", plan.reason);
        return 0;
    }
    if (!plan.supported) {
        snprintf(g_gpu_err, sizeof(g_gpu_err), "model is not supported by the GPU kernel set: %s",
                 plan.reason);
        return 0;
    }

    g_gpu_err[0] = '\0';
    return 1;
}

gpu_engine *gpu_engine_load(const engine_config *cfg)
{
    (void)cfg;
    if (!gpu_engine_available()) {
        snprintf(g_gpu_err, sizeof(g_gpu_err),
                 "GPU backend is not built into this version (%s); use engine=auto or engine=cpu",
                 gpu_engine_status());
        return NULL;
    }
    /*
     * Phase 3: when gpu_engine_supports_model() returns 1, reserve the GPU
     * pool for the model weights/KV cache, transform the GGUF tensors into
     * the GPU layout and launch the transformer kernels here.
     */
    snprintf(g_gpu_err, sizeof(g_gpu_err),
             "GPU transformer kernels are not implemented yet (%s); use engine=auto or engine=cpu",
             gpu_plan_kernel_set());
    return NULL;
}

void gpu_engine_free(gpu_engine *e)
{
    (void)e;
}

const char *gpu_engine_model_name(const gpu_engine *e)
{
    (void)e;
    return "";
}

int gpu_engine_chat(gpu_engine *e, const chat_msg *msgs, int n_msgs,
                    const engine_params *p, engine_token_cb cb, void *ud,
                    int *out_prompt_tokens, int *out_completion_tokens)
{
    (void)e; (void)msgs; (void)n_msgs; (void)p; (void)cb; (void)ud;
    if (out_prompt_tokens) *out_prompt_tokens = 0;
    if (out_completion_tokens) *out_completion_tokens = 0;
    snprintf(g_gpu_err, sizeof(g_gpu_err), "GPU transformer kernels are not implemented yet");
    return -1;
}

const char *gpu_engine_last_error(void)
{
    return g_gpu_err[0] ? g_gpu_err : "unknown GPU backend error";
}
