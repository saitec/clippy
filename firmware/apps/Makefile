# Build the FACE pod's garment app as a Muse WASM app.
#   make WASI_SDK=/path/to/wasi-sdk-35.0 MUSE_SDK=/path/to/muse-gadget-sdk/apps/sdk
# Inside the Muse SDK, `sdk/build.py garment` does the same and also checks the
# imports against api.capabilities.json. (c) 2026 the Clippy crew. Apache-2.0.
WASI_SDK ?= /opt/wasi-sdk
MUSE_SDK ?= ../../../muse-gadget-sdk/apps/sdk
CFLAGS = --target=wasm32-wasip1 -O2 -nostdlib -I$(MUSE_SDK) -Wall -Wextra -Werror
LDFLAGS = -Wl,--no-entry -Wl,--strip-debug -Wl,-z,stack-size=16384

garment.wasm: garment.c
	$(WASI_SDK)/bin/clang $(CFLAGS) $(LDFLAGS) -o $@ $<

clean:
	rm -f garment.wasm garment.o
.PHONY: clean
