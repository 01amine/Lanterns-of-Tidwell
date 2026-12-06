#version 450
layout(push_constant) uniform PC { vec4 rect; vec4 uv; vec4 color; vec4 params; vec4 extra; } pc;
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(location = 0) in vec2 vLocal;
layout(location = 1) in vec2 vUV;
layout(location = 0) out vec4 outColor;
void main() {
    if (pc.extra.x < 0.5) {                       // textured sprite
        vec4 t = texture(tex, vUV) * pc.color;
        if (t.a < 0.01) discard;
        outColor = t;
        return;
    }
    vec2 half_ = pc.rect.zw * 0.5;                // rounded-box SDF with optional glow
    float r = min(pc.params.x, min(half_.x, half_.y));
    vec2 q = abs(vLocal) - half_ + r;
    float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
    float fill = clamp(0.5 - d, 0.0, 1.0);
    float glow = pc.params.y > 0.0 ? exp(-max(d, 0.0) / (pc.params.y * 0.35)) * 0.6 : 0.0;
    outColor = vec4(pc.color.rgb, max(fill, glow) * pc.color.a);
}
