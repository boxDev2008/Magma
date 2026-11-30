#pragma once

// Dear ImGui backend for mgapp.h + mgfx.h.
//
// Usage:
//     ImGui::CreateContext();
//     mg_imgui_init();                      // after mgfx_init
//     ...
//     on event:   mg_imgui_event(event);
//     per frame:  mg_imgui_new_frame(); ImGui::NewFrame(); ...widgets... ImGui::Render();
//                 then, inside a pass (after mgfx_bind_pass): mg_imgui_render();
//     ...
//     mg_imgui_shutdown();                  // before mgfx_shutdown
//     ImGui::DestroyContext();
//
// The mgapp/mgfx implementations (MG_IMPL) can live in a C translation unit;
// this file only needs their declarations.

#include "vendor/imgui.h"

#include "../../mgapp.h"
#include "../../mgfx.h"

#include <stdint.h>

void mg_imgui_init(void);
void mg_imgui_shutdown(void);

void mg_imgui_event(const mgapp_event *event);
void mg_imgui_new_frame(void);
void mg_imgui_render(void);

ImGuiKey mg_key_to_imgui_key(mg_key key);

// Images passed to ImGui::Image and friends are drawn with a linear, clamped sampler.
static inline ImTextureID mg_imgui_texture(mgfx_image image) { return (ImTextureID)(uintptr_t)image; }
