#version 300 es
precision highp float;

// Draws one light's shadow: black, as see-through as that light is weak at this pixel,
// so the shadow only removes that light and never the ambient light.

const int LIGHT_DIRECTIONAL = 0;
const int LIGHT_POINT       = 1;
const int LIGHT_SPOTLIGHT   = 2;

#define MAX_LIGHTS 16

// Must match LightData in fragmentshader.glsl (Renderer2D fills both the same way).
struct LightData
{
    int   type;
    vec3  position;
    vec2  scale;
    vec2  direction;
    float radius;
    vec4  color;
    float intensity;
};

uniform LightData u_Lights[MAX_LIGHTS];
uniform int       u_LightIndex;      // the light this shadow belongs to
uniform float     u_ShadowStrength;  // 0..1, from LightComponent
uniform vec3      GlobalAmbientLight;

in vec2 vWorldPos;

out vec4 outColor;

// How strongly the light reaches this point, 0..1.
// Same falloff and cone as EvaluateLight in fragmentshader.glsl: change both together.
//   Directional: no falloff.
//   Point:       distance falloff.
//   Spotlight:   distance falloff, then the cone.
float Attenuation(LightData light, vec2 fragPos)
{
    if (light.type == LIGHT_DIRECTIONAL)
        return 1.0;

    // Point and Spotlight: distance falloff
    vec2  safeScale  = max(abs(light.scale), vec2(0.0001));
    vec2  scaledDiff = (light.position.xy - fragPos) / safeScale;
    float r          = max(light.radius, 0.0001);

    float attenuation = clamp(1.0 - length(scaledDiff) / r, 0.0, 1.0);
    attenuation *= attenuation;

    // Spotlight only: fade outside the cone
    if (light.type == LIGHT_SPOTLIGHT)
    {
        vec2  toFrag    = fragPos - light.position.xy;
        float toLen     = length(toFrag);
        vec2  spotDir   = length(light.direction) > 0.0001 ? normalize(light.direction) : vec2(1.0, 0.0);
        vec2  dirToFrag = toLen > 0.0001 ? toFrag / toLen : spotDir;

        attenuation *= smoothstep(0.707, 0.906, dot(dirToFrag, spotDir));
    }

    return attenuation; // a point light ends here
}

void main()
{
    LightData light       = u_Lights[u_LightIndex];
    float     attenuation = Attenuation(light, vWorldPos);

    float lightAmount   = light.intensity * light.color.a * max(light.color.r, max(light.color.g, light.color.b)) * attenuation;
    float ambientAmount = max(GlobalAmbientLight.r, max(GlobalAmbientLight.g, GlobalAmbientLight.b));

    float alpha = u_ShadowStrength * lightAmount / max(ambientAmount + lightAmount, 0.0001);
    if (alpha <= 0.0)
        discard;

    outColor = vec4(0.0, 0.0, 0.0, alpha);
}
