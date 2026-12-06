#version 450
// One quad per draw; all geometry comes from push constants (no vertex buffer).
layout(push_constant) uniform PC {
    vec4 rect;     // x, y, w, h in pixels (top-left origin)
    vec4 uv;       // u0, v0, u1, v1
    vec4 color;    // tint (multiplied with texture)
    vec4 params;   // x = corner radius px, y = glow px, zw = viewport size
    vec4 extra;    // x = mode (0 textured, 1 SDF shape)
} pc;
layout(location = 0) out vec2 vLocal;
layout(location = 1) out vec2 vUV;
void main() {
    const vec2 corners[6] = vec2[](vec2(0,0), vec2(1,0), vec2(1,1), vec2(0,0), vec2(1,1), vec2(0,1));
    vec2 c = corners[gl_VertexIndex];
    float g = pc.extra.x > 0.5 ? pc.params.y : 0.0;
    vec2 pos = pc.rect.xy - g + c * (pc.rect.zw + 2.0 * g);
    vLocal = pos - (pc.rect.xy + pc.rect.zw * 0.5);
    vUV = mix(pc.uv.xy, pc.uv.zw, c);
    gl_Position = vec4(pos / pc.params.zw * 2.0 - 1.0, 0.0, 1.0);
}
