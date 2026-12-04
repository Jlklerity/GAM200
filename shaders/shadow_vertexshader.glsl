#version 300 es

layout(location = 0) in vec2  aPosition; 

uniform mat4 u_ViewProjection;

out vec2 vWorldPos;

void main()
{
    vWorldPos   = aPosition;
    gl_Position = u_ViewProjection * vec4(aPosition, 0.0, 1.0);
}
