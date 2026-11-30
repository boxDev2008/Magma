#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
../../bin/Release/magma-shdc -i shader.glsl -o imgui_shader.h -l spirv,hlsl5,glsl430,glsl300es,msl
