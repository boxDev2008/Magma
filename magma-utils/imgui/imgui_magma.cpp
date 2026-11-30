#include "imgui_magma.h"

#include "imgui_shader.h"

#include <float.h>
#include <string.h>

namespace
{
    struct BackendData
    {
        mgfx_pipeline pipeline = nullptr;
        mgfx_image font = nullptr;
        mgfx_sampler sampler = nullptr;

        mgfx_buffer vb = nullptr;
        mgfx_buffer ib = nullptr;
        size_t vb_capacity = 0;     // in vertices
        size_t ib_capacity = 0;     // in indices

        ImVector<ImDrawVert> vertices;
        ImVector<ImDrawIdx> indices;
    };

    BackendData *bd = nullptr;

    mgfx_buffer create_buffer(mgfx_buffer_usage usage, size_t size)
    {
        mgfx_buffer_create_info info = {};
        info.size = size;
        info.usage = usage;
        info.memory = MGFX_MEMORY_DEVICE;
        return mgfx_create_buffer(&info);
    }

    // Grows a buffer to hold at least `needed` elements (buffer destruction is deferred by mgfx).
    void ensure_capacity(mgfx_buffer *buffer, size_t *capacity, size_t needed, size_t element_size, mgfx_buffer_usage usage)
    {
        if (*buffer && needed <= *capacity)
            return;
        if (*buffer)
            mgfx_destroy_buffer(*buffer);
        *capacity = needed + needed / 2 + 1024;
        *buffer = create_buffer(usage, *capacity * element_size);
    }

    void update_modifiers(ImGuiIO &io)
    {
        io.AddKeyEvent(ImGuiMod_Ctrl, mgapp_key_down(MG_KEY_LCONTROL) || mgapp_key_down(MG_KEY_RCONTROL));
        io.AddKeyEvent(ImGuiMod_Shift, mgapp_key_down(MG_KEY_LSHIFT) || mgapp_key_down(MG_KEY_RSHIFT));
        io.AddKeyEvent(ImGuiMod_Alt, mgapp_key_down(MG_KEY_LALT) || mgapp_key_down(MG_KEY_RALT));
        io.AddKeyEvent(ImGuiMod_Super, mgapp_key_down(MG_KEY_LSUPER) || mgapp_key_down(MG_KEY_RSUPER));
    }

    int imgui_mouse_button(mg_mouse_button button)
    {
        switch (button)
        {
            case MG_MOUSE_BUTTON_LEFT: return 0;
            case MG_MOUSE_BUTTON_RIGHT: return 1;
            case MG_MOUSE_BUTTON_MIDDLE: return 2;
            default: return -1;
        }
    }
}

ImGuiKey mg_key_to_imgui_key(mg_key key)
{
    switch (key)
    {
        case MG_KEY_TAB: return ImGuiKey_Tab;
        case MG_KEY_LEFT: return ImGuiKey_LeftArrow;
        case MG_KEY_RIGHT: return ImGuiKey_RightArrow;
        case MG_KEY_UP: return ImGuiKey_UpArrow;
        case MG_KEY_DOWN: return ImGuiKey_DownArrow;
        case MG_KEY_PAGE_UP: return ImGuiKey_PageUp;
        case MG_KEY_PAGE_DOWN: return ImGuiKey_PageDown;
        case MG_KEY_HOME: return ImGuiKey_Home;
        case MG_KEY_END: return ImGuiKey_End;
        case MG_KEY_INSERT: return ImGuiKey_Insert;
        case MG_KEY_DELETE: return ImGuiKey_Delete;
        case MG_KEY_BACKSPACE: return ImGuiKey_Backspace;
        case MG_KEY_SPACE: return ImGuiKey_Space;
        case MG_KEY_ENTER: return ImGuiKey_Enter;
        case MG_KEY_ESCAPE: return ImGuiKey_Escape;
        case MG_KEY_APOSTROPHE: return ImGuiKey_Apostrophe;
        case MG_KEY_COMMA: return ImGuiKey_Comma;
        case MG_KEY_MINUS: return ImGuiKey_Minus;
        case MG_KEY_PERIOD: return ImGuiKey_Period;
        case MG_KEY_SLASH: return ImGuiKey_Slash;
        case MG_KEY_SEMICOLON: return ImGuiKey_Semicolon;
        case MG_KEY_EQUAL: return ImGuiKey_Equal;
        case MG_KEY_LBRACKET: return ImGuiKey_LeftBracket;
        case MG_KEY_BACKSLASH: return ImGuiKey_Backslash;
        case MG_KEY_RBRACKET: return ImGuiKey_RightBracket;
        case MG_KEY_GRAVE: return ImGuiKey_GraveAccent;
        case MG_KEY_CAPITAL: return ImGuiKey_CapsLock;
        case MG_KEY_SCROLL: return ImGuiKey_ScrollLock;
        case MG_KEY_NUMLOCK: return ImGuiKey_NumLock;
        case MG_KEY_PRINT_SCREEN: return ImGuiKey_PrintScreen;
        case MG_KEY_PAUSE: return ImGuiKey_Pause;
        case MG_KEY_NUMPAD0: return ImGuiKey_Keypad0;
        case MG_KEY_NUMPAD1: return ImGuiKey_Keypad1;
        case MG_KEY_NUMPAD2: return ImGuiKey_Keypad2;
        case MG_KEY_NUMPAD3: return ImGuiKey_Keypad3;
        case MG_KEY_NUMPAD4: return ImGuiKey_Keypad4;
        case MG_KEY_NUMPAD5: return ImGuiKey_Keypad5;
        case MG_KEY_NUMPAD6: return ImGuiKey_Keypad6;
        case MG_KEY_NUMPAD7: return ImGuiKey_Keypad7;
        case MG_KEY_NUMPAD8: return ImGuiKey_Keypad8;
        case MG_KEY_NUMPAD9: return ImGuiKey_Keypad9;
        case MG_KEY_DECIMAL: return ImGuiKey_KeypadDecimal;
        case MG_KEY_DIVIDE: return ImGuiKey_KeypadDivide;
        case MG_KEY_MULTIPLY: return ImGuiKey_KeypadMultiply;
        case MG_KEY_SUBTRACT: return ImGuiKey_KeypadSubtract;
        case MG_KEY_ADD: return ImGuiKey_KeypadAdd;
        case MG_KEY_NUMPAD_EQUAL: return ImGuiKey_KeypadEqual;
        case MG_KEY_LSHIFT: return ImGuiKey_LeftShift;
        case MG_KEY_LCONTROL: return ImGuiKey_LeftCtrl;
        case MG_KEY_LALT: return ImGuiKey_LeftAlt;
        case MG_KEY_LSUPER: return ImGuiKey_LeftSuper;
        case MG_KEY_RSHIFT: return ImGuiKey_RightShift;
        case MG_KEY_RCONTROL: return ImGuiKey_RightCtrl;
        case MG_KEY_RALT: return ImGuiKey_RightAlt;
        case MG_KEY_RSUPER: return ImGuiKey_RightSuper;
        case MG_KEY_APPS: return ImGuiKey_Menu;
        case MG_KEY_0: return ImGuiKey_0;
        case MG_KEY_1: return ImGuiKey_1;
        case MG_KEY_2: return ImGuiKey_2;
        case MG_KEY_3: return ImGuiKey_3;
        case MG_KEY_4: return ImGuiKey_4;
        case MG_KEY_5: return ImGuiKey_5;
        case MG_KEY_6: return ImGuiKey_6;
        case MG_KEY_7: return ImGuiKey_7;
        case MG_KEY_8: return ImGuiKey_8;
        case MG_KEY_9: return ImGuiKey_9;
        case MG_KEY_A: return ImGuiKey_A;
        case MG_KEY_B: return ImGuiKey_B;
        case MG_KEY_C: return ImGuiKey_C;
        case MG_KEY_D: return ImGuiKey_D;
        case MG_KEY_E: return ImGuiKey_E;
        case MG_KEY_F: return ImGuiKey_F;
        case MG_KEY_G: return ImGuiKey_G;
        case MG_KEY_H: return ImGuiKey_H;
        case MG_KEY_I: return ImGuiKey_I;
        case MG_KEY_J: return ImGuiKey_J;
        case MG_KEY_K: return ImGuiKey_K;
        case MG_KEY_L: return ImGuiKey_L;
        case MG_KEY_M: return ImGuiKey_M;
        case MG_KEY_N: return ImGuiKey_N;
        case MG_KEY_O: return ImGuiKey_O;
        case MG_KEY_P: return ImGuiKey_P;
        case MG_KEY_Q: return ImGuiKey_Q;
        case MG_KEY_R: return ImGuiKey_R;
        case MG_KEY_S: return ImGuiKey_S;
        case MG_KEY_T: return ImGuiKey_T;
        case MG_KEY_U: return ImGuiKey_U;
        case MG_KEY_V: return ImGuiKey_V;
        case MG_KEY_W: return ImGuiKey_W;
        case MG_KEY_X: return ImGuiKey_X;
        case MG_KEY_Y: return ImGuiKey_Y;
        case MG_KEY_Z: return ImGuiKey_Z;
        case MG_KEY_F1: return ImGuiKey_F1;
        case MG_KEY_F2: return ImGuiKey_F2;
        case MG_KEY_F3: return ImGuiKey_F3;
        case MG_KEY_F4: return ImGuiKey_F4;
        case MG_KEY_F5: return ImGuiKey_F5;
        case MG_KEY_F6: return ImGuiKey_F6;
        case MG_KEY_F7: return ImGuiKey_F7;
        case MG_KEY_F8: return ImGuiKey_F8;
        case MG_KEY_F9: return ImGuiKey_F9;
        case MG_KEY_F10: return ImGuiKey_F10;
        case MG_KEY_F11: return ImGuiKey_F11;
        case MG_KEY_F12: return ImGuiKey_F12;
        case MG_KEY_F13: return ImGuiKey_F13;
        case MG_KEY_F14: return ImGuiKey_F14;
        case MG_KEY_F15: return ImGuiKey_F15;
        case MG_KEY_F16: return ImGuiKey_F16;
        case MG_KEY_F17: return ImGuiKey_F17;
        case MG_KEY_F18: return ImGuiKey_F18;
        case MG_KEY_F19: return ImGuiKey_F19;
        case MG_KEY_F20: return ImGuiKey_F20;
        case MG_KEY_F21: return ImGuiKey_F21;
        case MG_KEY_F22: return ImGuiKey_F22;
        case MG_KEY_F23: return ImGuiKey_F23;
        case MG_KEY_F24: return ImGuiKey_F24;
        default: return ImGuiKey_None;
    }
}

void mg_imgui_init(void)
{
    IM_ASSERT(bd == nullptr && "mg_imgui_init called twice");
    bd = IM_NEW(BackendData)();

    ImGuiIO &io = ImGui::GetIO();
    io.BackendPlatformName = "mgapp";
    io.BackendRendererName = "mgfx";
    io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;

    ImGuiPlatformIO &platform_io = ImGui::GetPlatformIO();
    platform_io.Platform_GetClipboardTextFn = [](ImGuiContext *) -> const char * { return mgapp_get_clipboard(); };
    platform_io.Platform_SetClipboardTextFn = [](ImGuiContext *, const char *text) { mgapp_set_clipboard(text); };

    unsigned char *pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

    mgfx_image_create_info font_info = {};
    font_info.subimages[0] = pixels;
    font_info.format = MGFX_FORMAT_RGBA8_UNORM;
    font_info.type = MGFX_IMAGE_TYPE_2D;
    font_info.usage = MGFX_IMAGE_USAGE_SAMPLED;
    font_info.width = (uint32_t)width;
    font_info.height = (uint32_t)height;
    bd->font = mgfx_create_image(&font_info);
    io.Fonts->SetTexID(mg_imgui_texture(bd->font));

    mgfx_sampler_create_info sampler_info = {};
    sampler_info.min_filter = MGFX_SAMPLER_FILTER_LINEAR;
    sampler_info.mag_filter = MGFX_SAMPLER_FILTER_LINEAR;
    sampler_info.address_mode_u = MGFX_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.address_mode_v = MGFX_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.address_mode_w = MGFX_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    bd->sampler = mgfx_create_sampler(&sampler_info);

    // ImDrawVert: pos (float2), uv (float2), col (packed RGBA8).
    mgfx_pipeline_create_info pipeline_info = {};
    pipeline_info.shader = get_imgui_shader(mgfx_get_shader_lang());
    pipeline_info.vertex_layout[0] = MGFX_VERTEX_FORMAT_FLOAT2;
    pipeline_info.vertex_layout[1] = MGFX_VERTEX_FORMAT_FLOAT2;
    pipeline_info.vertex_layout[2] = MGFX_VERTEX_FORMAT_UBYTE4N;
    pipeline_info.primitive_topology = MGFX_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    pipeline_info.cull_mode = MGFX_CULL_MODE_NONE;
    pipeline_info.color_blend.blend_enabled = true;
    pipeline_info.color_blend.src_color_blend_factor = MGFX_BLEND_FACTOR_SRC_ALPHA;
    pipeline_info.color_blend.dst_color_blend_factor = MGFX_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    pipeline_info.color_blend.color_blend_op = MGFX_BLEND_OP_ADD;
    pipeline_info.color_blend.src_alpha_blend_factor = MGFX_BLEND_FACTOR_ONE;
    pipeline_info.color_blend.dst_alpha_blend_factor = MGFX_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    pipeline_info.color_blend.alpha_blend_op = MGFX_BLEND_OP_ADD;
    bd->pipeline = mgfx_create_pipeline(&pipeline_info);

    static_assert(sizeof(ImDrawVert) == 20, "mg_imgui expects the default ImDrawVert layout");
    static_assert(sizeof(ImDrawIdx) == 2, "mg_imgui expects 16 bit indices");
}

void mg_imgui_shutdown(void)
{
    if (!bd)
        return;

    mgfx_destroy_pipeline(bd->pipeline);
    mgfx_destroy_sampler(bd->sampler);
    mgfx_destroy_image(bd->font);
    if (bd->vb) mgfx_destroy_buffer(bd->vb);
    if (bd->ib) mgfx_destroy_buffer(bd->ib);

    ImGuiIO &io = ImGui::GetIO();
    io.Fonts->SetTexID(0);
    io.BackendPlatformName = nullptr;
    io.BackendRendererName = nullptr;
    io.BackendFlags &= ~ImGuiBackendFlags_RendererHasVtxOffset;

    IM_DELETE(bd);
    bd = nullptr;
}

void mg_imgui_event(const mgapp_event *event)
{
    ImGuiIO &io = ImGui::GetIO();

    switch (event->type)
    {
        case MGAPP_EVENT_KEY_DOWN:
        case MGAPP_EVENT_KEY_UP:
        {
            update_modifiers(io);
            const ImGuiKey key = mg_key_to_imgui_key(event->key);
            if (key != ImGuiKey_None)
                io.AddKeyEvent(key, event->type == MGAPP_EVENT_KEY_DOWN);
            break;
        }
        case MGAPP_EVENT_CHAR:
            if (event->codepoint >= 32 && event->codepoint != 127)
                io.AddInputCharacter(event->codepoint);
            break;
        case MGAPP_EVENT_MOUSE_DOWN:
        case MGAPP_EVENT_MOUSE_UP:
        {
            const int button = imgui_mouse_button(event->mouse.button);
            if (button >= 0)
                io.AddMouseButtonEvent(button, event->type == MGAPP_EVENT_MOUSE_DOWN);
            break;
        }
        case MGAPP_EVENT_MOUSE_MOVE:
            io.AddMousePosEvent((float)event->mouse.x, (float)event->mouse.y);
            break;
        case MGAPP_EVENT_MOUSE_SCROLL:
            io.AddMouseWheelEvent(0.0f, (float)event->mouse.scroll);
            break;
        default:
            break;
    }
}

void mg_imgui_new_frame(void)
{
    ImGuiIO &io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)mgapp_width(), (float)mgapp_height());
    io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);

    const float dt = mgapp_delta_time();
    io.DeltaTime = (dt > 0.0f && dt < 1.0f) ? dt : 1.0f / 60.0f;

    if (mgapp_mouse_inside())
        io.AddMousePosEvent((float)mgapp_mouse_x(), (float)mgapp_mouse_y());
    else if (!ImGui::IsAnyMouseDown())
        io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
}

void mg_imgui_render(void)
{
    ImDrawData *draw_data = ImGui::GetDrawData();
    if (!draw_data || draw_data->TotalVtxCount == 0 || draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f)
        return;

    // Gather all lists into one vertex and one index buffer.
    bd->vertices.resize(draw_data->TotalVtxCount);
    bd->indices.resize(draw_data->TotalIdxCount);
    ImDrawVert *vtx = bd->vertices.Data;
    ImDrawIdx *idx = bd->indices.Data;
    for (const ImDrawList *list : draw_data->CmdLists)
    {
        memcpy(vtx, list->VtxBuffer.Data, list->VtxBuffer.Size * sizeof(ImDrawVert));
        memcpy(idx, list->IdxBuffer.Data, list->IdxBuffer.Size * sizeof(ImDrawIdx));
        vtx += list->VtxBuffer.Size;
        idx += list->IdxBuffer.Size;
    }

    ensure_capacity(&bd->vb, &bd->vb_capacity, (size_t)draw_data->TotalVtxCount, sizeof(ImDrawVert), MGFX_BUFFER_USAGE_VERTEX);
    ensure_capacity(&bd->ib, &bd->ib_capacity, (size_t)draw_data->TotalIdxCount, sizeof(ImDrawIdx), MGFX_BUFFER_USAGE_INDEX);
    mgfx_update_buffer(bd->vb, 0, bd->vertices.size_in_bytes(), bd->vertices.Data);
    mgfx_update_buffer(bd->ib, 0, bd->indices.size_in_bytes(), bd->indices.Data);

    struct { float disp_size[2]; } params = { { draw_data->DisplaySize.x, draw_data->DisplaySize.y } };

    mgfx_bind_pipeline(bd->pipeline);
    mgfx_bind_uniforms(0, sizeof(params), &params);
    mgfx_bind_vertex_buffer(bd->vb);
    mgfx_bind_index_buffer(bd->ib, MGFX_INDEX_TYPE_UINT16);

    const ImVec2 clip_off = draw_data->DisplayPos;
    const float fb_w = draw_data->DisplaySize.x, fb_h = draw_data->DisplaySize.y;

    ImTextureID bound = 0;
    uint32_t global_vtx = 0, global_idx = 0;

    for (const ImDrawList *list : draw_data->CmdLists)
    {
        for (const ImDrawCmd &cmd : list->CmdBuffer)
        {
            if (cmd.UserCallback)
            {
                if (cmd.UserCallback != ImDrawCallback_ResetRenderState)
                    cmd.UserCallback(list, &cmd);
                continue;
            }

            ImVec2 clip_min(cmd.ClipRect.x - clip_off.x, cmd.ClipRect.y - clip_off.y);
            ImVec2 clip_max(cmd.ClipRect.z - clip_off.x, cmd.ClipRect.w - clip_off.y);
            if (clip_min.x < 0.0f) clip_min.x = 0.0f;
            if (clip_min.y < 0.0f) clip_min.y = 0.0f;
            if (clip_max.x > fb_w) clip_max.x = fb_w;
            if (clip_max.y > fb_h) clip_max.y = fb_h;
            if (clip_max.x <= clip_min.x || clip_max.y <= clip_min.y)
                continue;

            const ImTextureID texture = cmd.GetTexID();
            if (texture != bound)
            {
                mgfx_bind_sampled_image((mgfx_image)(uintptr_t)texture, bd->sampler, 0);
                bound = texture;
            }

            mgfx_scissor((int32_t)clip_min.x, (int32_t)clip_min.y,
                (uint32_t)(clip_max.x - clip_min.x), (uint32_t)(clip_max.y - clip_min.y));
            mgfx_draw_indexed(cmd.ElemCount, global_idx + cmd.IdxOffset, (int32_t)(global_vtx + cmd.VtxOffset));
        }

        global_vtx += (uint32_t)list->VtxBuffer.Size;
        global_idx += (uint32_t)list->IdxBuffer.Size;
    }

    mgfx_scissor(0, 0, (uint32_t)fb_w, (uint32_t)fb_h);
}
