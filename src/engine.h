/* engine.h - LLM inference backend (llama.cpp on PS4, demo stub on host) */
#ifndef PS4LLM_ENGINE_H
#define PS4LLM_ENGINE_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct engine engine;

/* Which compute engine to use.
 *   AUTO : GPU if it is available and supports the model, otherwise CPU
 *   CPU  : always llama.cpp on the PS4 Jaguar CPU cores
 *   GPU  : require the GCN/GnmDriver backend (errors if unavailable)
 */
typedef enum {
    ENGINE_MODE_AUTO = 0,
    ENGINE_MODE_CPU  = 1,
    ENGINE_MODE_GPU  = 2
} engine_mode;

typedef struct {
    const char *model_path;
    int n_ctx;
    int n_threads;
    int n_batch;
    int n_gpu_layers;
    int engine_mode;   /* engine_mode value; 0 (AUTO) if zero-initialised */
} engine_config;

typedef struct {
    const char *role;
    const char *content;
} chat_msg;

typedef struct {
    float    temperature;
    float    top_p;
    float    min_p;
    int      top_k;
    int      max_tokens;
    unsigned seed;
} engine_params;

/* receives a generated text piece; return 0 to stop generation early */
typedef int (*engine_token_cb)(const char *piece, void *ud);

engine     *engine_load(const engine_config *cfg);
void        engine_free(engine *e);
const char *engine_backend(void);
const char *engine_model_name(const engine *e);

/* Backend capability/status helpers (used by /health, /api/info and banner). */
const char *engine_mode_name(int mode);     /* "auto" / "cpu" / "gpu" */
int         engine_gpu_available(void);     /* 1 when a GPU backend is compiled in */
const char *engine_gpu_name(void);          /* e.g. "gcn-gpu" */
const char *engine_gpu_status(void);        /* human-readable status text */
int         engine_gpu_selftest(char *detail, size_t detailsz); /* phase 2 compute self-test */

/* 0 on success, -1 on error (message via engine_last_error) */
int         engine_chat(engine *e, const chat_msg *msgs, int n_msgs,
                        const engine_params *p, engine_token_cb cb, void *ud,
                        int *out_prompt_tokens, int *out_completion_tokens);
const char *engine_last_error(void);

#ifdef __cplusplus
}
#endif

#endif
