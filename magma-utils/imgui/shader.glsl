@name imgui

@stage vertex

layout(binding = 0) uniform ImGuiParams
{
    vec2 dispSize;
};

layout(location = 0) in vec2 position;
layout(location = 1) in vec2 texcoord0;
layout(location = 2) in vec4 color0;

out vec2 uv;
out vec4 color;

void main()
{
    // ImGui positions are in pixels from the top left; mgfx clip space is y-up on every backend.
    vec2 ndc = position / dispSize * 2.0 - 1.0;
    gl_Position = vec4(ndc.x, -ndc.y, 0.0, 1.0);
    uv = texcoord0;
    color = color0;
}

@stage fragment

layout(binding = 0) uniform sampler2D tex;

in vec2 uv;
in vec4 color;
out vec4 fragColor;

void main()
{
    fragColor = texture(tex, uv) * color;
}
