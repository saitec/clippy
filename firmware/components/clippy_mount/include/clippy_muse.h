/* Muse link glue for Clippy. (c) 2026 the Clippy crew. Apache-2.0. */
#pragma once
#include <stdint.h>
#include "cJSON.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Same shape as the SDK's add_command(commands, name, description, required, optional). */
typedef void (*clippy_add_command_fn)(cJSON *commands, const char *name, const char *description,
                                          cJSON *required, cJSON *optional);   /* takes ownership */

void clippy_advertise_commands(cJSON *commands, clippy_add_command_fn add);

/* NULL when the command isn't a Clippy one. Otherwise a result the caller
 * returns from on_ws_command(), possibly {"_async": true}. */
cJSON *clippy_handle_command(const char *name, const cJSON *params, const char *request_id, uint64_t generation);

#ifdef __cplusplus
}
#endif
