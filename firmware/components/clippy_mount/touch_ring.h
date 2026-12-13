/* Capacitive touch ring under the pod's cap rim. (c) 2026 the Clippy crew. Apache-2.0. */
#pragma once
#include <stdbool.h>

typedef void (*touch_ring_cb_t)(bool down);   /* called from ISR context */

void touch_ring_init(int channel);
void touch_ring_enable(touch_ring_cb_t cb);
void touch_ring_disable(void);
