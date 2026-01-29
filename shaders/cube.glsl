// Shader Objective:
// This shader implements a shadow mapping technique with Phong lighting model.
// It consists of two passes:
// 1. Shadow Pass: Renders the scene from the light's perspective to create a depth map (shadow map).
// 2. Display Pass: Renders the scene from the camera's perspective, applying shadows and lighting.
//
// The Display Pass uses the shadow map to determine if a fragment is in shadow.
// It then applies ambient, diffuse, and specular lighting, factoring in the shadow information.
// Finally, it performs gamma correction for more accurate color representation.

@ctype mat4 HMM_Mat4
@ctype vec3 HMM_Vec3

//=== Shadow Pass ===
@vs ShadowVertexShader
@glsl_options fixup_clipspace // Map clipspace z from -1..+1 to 0..+1 on GL
uniform ShadowVertexShaderParams {
    mat4 modelViewProjection;
};
in vec4 position;
void main() {
    // Transform vertex to clip space for shadow mapping
    gl_Position = modelViewProjection * position;
}
@end

@fs ShadowFragmentShader
void main() {
    // Empty fragment shader for depth-only rendering
}
@end

@program shadow ShadowVertexShader ShadowFragmentShader

//=== Display Pass ===
@vs DisplayVertexShader
uniform DisplayVertexShaderParams {
    mat4 modelViewProjection;
    mat4 model;
    mat4 lightModelViewProjection;
    vec3 diffuseColor;
};
in vec4 position;
in vec3 normal;
out vec3 fragColor;
out vec4 lightSpacePosition;
out vec4 worldPosition;
out vec3 worldNormal;
void main() {
    // Transform vertex to clip space
    gl_Position = modelViewProjection * position;
    
    // Transform vertex to light space for shadow calculation
    lightSpacePosition = lightModelViewProjection * position;
    #if !SOKOL_GLSL
        lightSpacePosition.y = -lightSpacePosition.y;
    #endif
    
    // Calculate world space position and normal
    worldPosition = model * position;
    worldNormal = normalize((model * vec4(normal, 0.0)).xyz);
    
    // Pass diffuse color to fragment shader
    fragColor = diffuseColor;
}
@end

@fs DisplayFragmentShader
uniform DisplayFragmentShaderParams {
    vec3 lightDirection;
    vec3 cameraPosition;
};
uniform texture2D shadowMap;
uniform sampler shadowSampler;
in vec3 fragColor;
in vec4 lightSpacePosition;
in vec4 worldPosition;
in vec3 worldNormal;
out vec4 outputColor;
vec4 gamma(vec4 color) {
    float gamma = 1.0 / 2.2;
    return vec4(pow(color.xyz, vec3(gamma)), color.w);
}
void main() {
    float specularPower = 2.2;
    float ambientIntensity = 0.25;
    
    // Normalize vectors for lighting calculations
    vec3 normalizedLightDir = normalize(lightDirection);
    vec3 normalizedSurfaceNormal = normalize(worldNormal);
    
    // Calculate basic diffuse lighting
    float lightIntensity = dot(normalizedSurfaceNormal, normalizedLightDir);
    
    if (lightIntensity > 0.0) {
        // Calculate shadow map coordinates
        vec3 shadowMapCoord = lightSpacePosition.xyz / lightSpacePosition.w;
        vec3 shadowSamplePos = vec3((shadowMapCoord.xy + 1.0) * 0.5, shadowMapCoord.z);
        
        // Sample shadow map
        float shadowFactor = texture(sampler2DShadow(shadowMap, shadowSampler), shadowSamplePos);
        
        // Calculate diffuse lighting with shadow
        float diffuseIntensity = max(lightIntensity * shadowFactor, 0.0);
        
        // Calculate specular lighting
        vec3 viewDirection = normalize(cameraPosition - worldPosition.xyz);
        vec3 reflectedLightDir = reflect(-normalizedLightDir, normalizedSurfaceNormal);
        float specularFactor = max(dot(reflectedLightDir, viewDirection), 0.0);
        float specularIntensity = pow(specularFactor, specularPower) * lightIntensity * shadowFactor;
        
        // Combine ambient, diffuse, and specular lighting
        outputColor = vec4(vec3(specularIntensity) + (diffuseIntensity + ambientIntensity) * fragColor, 1.0);
    } else {
        // Apply only ambient lighting when surface faces away from light
        outputColor = vec4(fragColor * ambientIntensity, 1.0);
    }
    
    // Apply gamma correction
    outputColor = gamma(outputColor);
}
@end

@program display DisplayVertexShader DisplayFragmentShader

@vs SkyboxVertexShader
@glsl_options fixup_clipspace
uniform SkyboxVertexShaderParams {
    mat4 inverseProjection;
};
in vec3 position;
out vec3 rayDirection;
void main() {
    gl_Position = vec4(position.xy, 1.0, 1.0);
    vec4 ray = inverseProjection * gl_Position;
    rayDirection = ray.xyz / ray.w;
}
@end

@fs SkyboxFragmentShader

uniform SkyboxFragmentShaderParams {
    float elapsedTime;
    vec3 sunDirection;
    vec3 skyColorTop;
    vec3 skyColorBottom;
    vec3 sunColor;
    vec3 cloudColor;
    float cloudScale;
    float cloudSpeed;
};
in vec3 rayDirection;
out vec4 fragColor;

float hash(float n) { return fract(sin(n) * 43758.5453123); }

float noise(vec3 x) {
    vec3 p = floor(x);
    vec3 f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    float n = p.x + p.y * 157.0 + 113.0 * p.z;
    return mix(mix(mix(hash(n + 0.0), hash(n + 1.0), f.x),
                   mix(hash(n + 157.0), hash(n + 158.0), f.x), f.y),
               mix(mix(hash(n + 113.0), hash(n + 114.0), f.x),
                   mix(hash(n + 270.0), hash(n + 271.0), f.x), f.y), f.z);
}

float fbm(vec3 x) {
    float v = 0.0;
    float a = 0.5;
    vec3 shift = vec3(100);
    for (int i = 0; i < 5; ++i) {
        v += a * noise(x);
        x = x * 2.0 + shift;
        a *= 0.5;
    }
    return v;
}

float stylizedClouds(vec3 p) {
    float f = fbm(p * cloudScale + elapsedTime * cloudSpeed);
    f = smoothstep(0.3, 0.7, f);
    return f * f;
}

vec3 applyGammaCorrection(vec3 color) {
    float gamma = 1.0 / 2.2;
    return pow(color, vec3(gamma));
}

void main() {
    vec3 rayDirection = normalize(rayDirection);
    
    // Sky gradient
    float skyGradientFactor = smoothstep(-0.2, 0.5, rayDirection.y);
    vec3 skyColor = mix(skyColorBottom, skyColorTop, skyGradientFactor);
    
    // Stylized sun
    float sunVisibility = max(dot(rayDirection, sunDirection), 0.0);
    float sunIntensity = smoothstep(0.995, 0.999, sunVisibility);
    skyColor += sunColor * sunIntensity;
    
    // Stylized clouds
    float cloudDensity = stylizedClouds(rayDirection);
    cloudDensity *= smoothstep(0.0, 0.4, rayDirection.y);  // Limit clouds to upper part of sky
    vec3 finalCloudColor = mix(skyColor, cloudColor, cloudDensity);
    skyColor = mix(skyColor, finalCloudColor, cloudDensity);
    
    // Apply gamma correction
    fragColor = vec4(applyGammaCorrection(skyColor), 1.0);
}
@end

@program skybox SkyboxVertexShader SkyboxFragmentShader
