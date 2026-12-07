#!/bin/sh
# Builds prose.wasm (the speech library as WebAssembly) with clang alone: no Emscripten or WASI SDK, since
# libc/ and prose_web.c supply the little of the C library it needs. Usage: build.sh [output folder], default: here.
# Then serve the folder with index.html (fetch() does not load file:// pages).
set -e
cd "$(dirname "$0")/.."
out=${1:-web}
mkdir -p "$out"
clang --target=wasm32 -std=c99 -O2 -ffreestanding -nostdlib -mbulk-memory -DPROSE_STATIC \
	-Iweb/libc -Iinclude -Idll -Icommon -Idata -Idsp -Iframe -Iinput -Iparamgen -Iprosody -Ilexical -Itextrules -Iv1 \
	-Wl,--no-entry -Wl,-z,stack-size=1048576 -Wl,--strip-all \
	-Wl,--export=prose_set_voice -Wl,--export=prose_set_rate -Wl,--export=prose_set_pitch \
	-Wl,--export=prose_set_volume -Wl,--export=prose_set_word_mode -Wl,--export=prose_set_fast_read \
	-Wl,--export=prose_set_speak_punctuation -Wl,--export=prose_text_to_phoneme -Wl,--export=prose_error_string \
	-Wl,--export=prose_reset -Wl,--export=prose_last_firmware_error \
	-o "$out/prose.wasm" web/prose_web.c \
	dll/prose_api.c dll/prose_engine.c dll/prose_eng3.c dll/prose_eng1.c dll/prose_params.c common/prose_wave.c \
	common/prose_rom.c data/prose_data.c data/ds_layout.c data/ds_boot.c data/ds_textrules.c data/ds_lexical.c \
	data/ds_frame.c data/ds_prosody.c data/ds_paramgen.c dsp/prose_synth.c dsp/dsp_rom.c frame/frame_build.c \
	paramgen/pg_mem.c paramgen/pg_nodes.c paramgen/pg_run.c paramgen/pg_segment.c paramgen/pg_tracks.c \
	paramgen/pg_loci.c paramgen/pg_context.c prosody/pr_stage.c prosody/pr_phrase.c prosody/pr_duration.c \
	prosody/pr_f0.c lexical/lx_stage.c lexical/lx_lexicon.c lexical/lx_lts.c lexical/lx_allophone.c \
	input/in_stage.c input/in_host.c input/in_escape.c input/in_reset.c input/in_boot.c input/in_dsp.c \
	textrules/tr_stage.c textrules/tr_phoneme.c data/prose_v1_data.c v1/v1_mem.c v1/v1_board.c v1/v1_host.c \
	v1/v1_escape.c v1/v1_nodes.c v1/v1_input.c v1/v1_loop.c v1/v1_textrules.c v1/v1_lexical.c v1/v1_prosody.c \
	v1/v1_paramgen.c v1/v1_frame.c v1/v1_map.c
[ "$out" = web ] || cp web/index.html "$out/"
ls -l "$out/prose.wasm"
