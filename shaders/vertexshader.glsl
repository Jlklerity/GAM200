#version 300 es

layout(location = 0) in vec2  aPosition; // world space (model matrix applied on the CPU)
layout(location = 1) in vec2  aTexCoord;
layout(location = 2) in float aTexIndex; // texture slot

uniform mat4 u_ViewProjection;

out vec2       vUV;
flat out float vTexIndex;
out vec2       vWorldPos;

void main()
{
    vUV         = aTexCoord;
    vTexIndex   = aTexIndex;
    vWorldPos   = aPosition;
    gl_Position = u_ViewProjection * vec4(aPosition, 0.0, 1.0);
}
