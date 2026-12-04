#version 300 es
precision highp float;

uniform sampler2D u_Textures[16];  
uniform vec2  u_CellSize;
uniform vec4  u_GridColor;
uniform float u_Thickness;

// material and global scene ambient properties
uniform vec3  MaterialAmbient;
uniform vec3  MaterialDiffuse;
uniform vec3  MaterialSpecular;
uniform float ShininessFactor;
uniform vec3  GlobalAmbientLight;

// light properties
uniform vec3    LightAmbient;
uniform vec3    LightSpecular;
uniform vec3    LightDiffuse;

const int LIGHT_DIRECTIONAL = 0;
const int LIGHT_POINT       = 1;
const int LIGHT_SPOTLIGHT   = 2;

#define MAX_LIGHTS 16

struct LightData
{
    int   type;       // 0 = Directional, 1 = Point, 2 = Spotlight
    vec3  position;   // (Transform.x, Transform.y, Z-height above 2D plane)
    vec2  scale;      // Transform2D.scale (allows elliptical or scaled light radius)
    vec2  direction;  // 2D direction from DirectionalLightData / SpotLightData
    float radius;     // From PointLightData / SpotLightData
    vec4  color;      // Normalized RGBA [0.0 - 1.0] from Light::Color
    float intensity;  // m_intensity
};

uniform int       u_NumLights;
uniform LightData u_Lights[MAX_LIGHTS];

in vec2       vUV;
in vec2       vWorldPos;
flat in float vTexIndex;

out vec4 outColor;

vec4 SampleSlot(int slot, vec2 uv)
{
    switch (slot)
    {
        case 0:  return texture(u_Textures[0],  uv);
        case 1:  return texture(u_Textures[1],  uv);
        case 2:  return texture(u_Textures[2],  uv);
        case 3:  return texture(u_Textures[3],  uv);
        case 4:  return texture(u_Textures[4],  uv);
        case 5:  return texture(u_Textures[5],  uv);
        case 6:  return texture(u_Textures[6],  uv);
        case 7:  return texture(u_Textures[7],  uv);
        case 8:  return texture(u_Textures[8],  uv);
        case 9:  return texture(u_Textures[9],  uv);
        case 10: return texture(u_Textures[10], uv);
        case 11: return texture(u_Textures[11], uv);
        case 12: return texture(u_Textures[12], uv);
        case 13: return texture(u_Textures[13], uv);
        case 14: return texture(u_Textures[14], uv);
        default: return texture(u_Textures[15], uv);
    }   
}

void EvaluateLight(LightData light, vec3 N, vec3 V, vec3 fragPos, inout vec3 diffuse, inout vec3 specular)
{
    vec3  L;
    float attenuation = 1.0;

    if (light.type == LIGHT_DIRECTIONAL)
    {
        // Convert 2D direction into a 3D vector angling down (+Z) onto the 2D tilemap
        vec2 dir2D = length(light.direction) > 0.0001 ? normalize(light.direction) : vec2(0.0, -1.0);
        L = normalize(vec3(-dir2D, 1.0));
    }
    else
    {
        // Point & Spotlight share distance attenuation and fragment-to-light vector
         L = normalize(light.position - fragPos);

        vec2 safeScale  = max(abs(light.scale), vec2(0.0001));
        vec2 scaledDiff = (light.position.xy - fragPos.xy) / safeScale;
        float dist2D    = length(scaledDiff);

        float r = max(light.radius, 0.0001);
        attenuation = clamp(1.0 - (dist2D / r), 0.0, 1.0);
        attenuation *= attenuation; // Smooth quadratic falloff

        if (light.type == LIGHT_SPOTLIGHT)
        {
            vec2 toFrag    = fragPos.xy - light.position.xy;
            float toLen    = length(toFrag);
            vec2 spotDir   = length(light.direction) > 0.0001 ? normalize(light.direction) : vec2(1.0, 0.0);
            vec2 dirToFrag = toLen > 0.0001 ? toFrag / toLen : spotDir; // right under the light: inside the cone

            // 2D cone feathering (inner cone ~25 deg, outer cutoff ~45 deg)
            // Since SpotLightData only stores direction & radius, we use default smooth cone angles
            float theta     = dot(dirToFrag, spotDir);
            float innerCone = 0.906; // cos(25 degrees)
            float outerCone = 0.707; // cos(45 degrees)
            float spotEffect = smoothstep(outerCone, innerCone, theta);
            
            attenuation *= spotEffect;
        }
    }

    // Early out if pixel is outside light radius/cone
    if (attenuation <= 0.0) return;

    // Phong Diffuse
    float cosAngle = max(0.0, dot(N, L));

    // Phong Specular
    vec3  R = reflect(-L, N);
    float sIntensity = (cosAngle > 0.0) ? pow(max(0.0, dot(R, V)), max(ShininessFactor, 1.0)) : 0.0;

    // Combine Light Color (weighted by alpha & intensity) with Material properties
    vec3 lightPower = light.color.rgb * light.color.a * light.intensity * attenuation;

    diffuse  += MaterialDiffuse  * cosAngle   * lightPower;
    specular += MaterialSpecular * sIntensity * lightPower;

}

void main()
{
    vec2 cellUV    = vWorldPos / u_CellSize;
    vec2 pixelSize = fwidth(cellUV);
    
   if (vUV.x < -900.0) //for drawing the grid
    {
        // Never draw a line thinner than one pixel, or it flickers as the camera moves.
        vec2 halfWidth = max(vec2(u_Thickness * 0.5), pixelSize * 0.5);

        vec2 gridUV       = fract(cellUV);
        vec2 distFromLine = min(gridUV, 1.0 - gridUV); // distance to the nearest line, in cells

        if (distFromLine.x < halfWidth.x || distFromLine.y < halfWidth.y)
        {
            // Fade the grid out once a cell is only a few pixels wide.
            float density = max(pixelSize.x, pixelSize.y);
            float fade    = 1.0 - smoothstep(0.25, 0.5, density);

            outColor = vec4(u_GridColor.rgb, u_GridColor.a * fade);
        }
        else
        {
            discard; 
        }
    }
    else
    {
       vec4 texColor = SampleSlot(int(vTexIndex + 0.5), vUV);
        if (texColor.a < 0.01) discard;

        // Every 2D surface faces the camera, and the camera looks straight down at it.
        vec3 N       = vec3(0.0, 0.0, 1.0);
        vec3 V       = vec3(0.0, 0.0, 1.0);
        vec3 fragPos = vec3(vWorldPos, 0.0);

        vec3 ambient  = MaterialAmbient * GlobalAmbientLight;
        vec3 diffuse  = vec3(0.0);
        vec3 specular = vec3(0.0);

        int count = clamp(u_NumLights, 0, MAX_LIGHTS);
        for (int i = 0; i < count; ++i)
        {
            EvaluateLight(u_Lights[i], N, V, fragPos, diffuse, specular);
        }

        // Ambient and diffuse tint the sprite; specular is a highlight added on top.
        outColor = vec4(texColor.rgb * (ambient + diffuse) + specular, texColor.a);
    }
}
