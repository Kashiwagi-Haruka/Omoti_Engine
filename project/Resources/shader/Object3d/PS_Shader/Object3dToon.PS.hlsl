#include "../Object3d.hlsli"
struct Material
{
    float4 color;
    int enableLighting;
    float3 padding;
    float4x4 uvTransform;
    float shininess;
    float environmentCoefficient;
    int grayscaleEnabled;
    int sepiaEnabled;
    float distortionStrength;
    float distortionFalloff;
    float4 outlineColor;
    float outlineWidth;
    int dissolveEnabled;
    float dissolveThreshold;
    float dissolveEdgeWidth;
    float4 dissolveEdgeColor;
};
struct DirectionalLight
{
    float4 color;
    float3 direction;
    float intensity;
    int shadowEnabled;
    float3 padding;
};
struct PointLight
{
    float4 color;
    float3 position;
    float intensity;
    float radius;
    float decay;
    int shadowEnabled;
    float padding;
};
struct PointLightCount
{
    uint count;
    float3 padding;
};
struct SpotLight
{
    float4 color;
    float3 position;
    float intensity;
    float3 direction;
    float distance;
    float decay;
    float cosAngle;
    float cosFalloffStart;
    int shadowEnabled;
    float padding;
};
struct SpotLightCount
{
    uint count;
    float3 padding;
};
struct AreaLight
{
    float4 color;
    float3 position;
    float intensity;
    float3 normal;
    float width;
    float height;
    float radius;
    float decay;
    int shadowEnabled;
    float3 padding;
};
struct AreaLightCount
{
    uint count;
    float3 padding;
};
struct Camera
{
    float3 worldPosition;
    float padding;
    float2 screenSize;
    int fullscreenGrayscaleEnabled;
    int fullscreenSepiaEnabled;
    float2 padding2;
};
ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<DirectionalLight> gDirectionalLight : register(b3);
ConstantBuffer<Camera> gCamera : register(b4);
ConstantBuffer<PointLightCount> gPointLightCount : register(b5);
ConstantBuffer<SpotLightCount> gSpotLightCount : register(b6);
ConstantBuffer<AreaLightCount> gAreaLightCount : register(b7);
StructuredBuffer<SpotLight> gSpotLights : register(t2);
StructuredBuffer<PointLight> gPointLights : register(t1);
StructuredBuffer<AreaLight> gAreaLights : register(t3);
Texture2D<float4> gTexture : register(t0);
TextureCube<float4> gEnvironmentTexture : register(t4);
SamplerState gSampler : register(s0);
struct PixelShaderOutput
{
    float4 color : SV_TARGET0;
};

static const float kToonShadowThreshold = 0.5f;
static const float kToonShadowSoftness = 0.04f;
static const float kToonShadowStrength = 0.35f;
static const float kToonLightIntensityMax = 1.00f;

float3 ApplyGrayscale(float3 color)
{
    if (gMaterial.grayscaleEnabled == 0)
    {
        return color;
    }
    float y = dot(color, float3(0.2125f, 0.7154f, 0.0721f));
    return float3(y, y, y);
}
float3 ApplySepia(float3 color)
{
    if (gMaterial.sepiaEnabled == 0)
    {
        return color;
    }

    float3 sepia;
    sepia.r = dot(color, float3(0.393f, 0.769f, 0.189f));
    sepia.g = dot(color, float3(0.349f, 0.686f, 0.168f));
    sepia.b = dot(color, float3(0.272f, 0.534f, 0.131f));
    return saturate(sepia);
}
float ComputeToonShadowMask(float NdotL)
{
    float saturatedNdotL = saturate(NdotL);
    return smoothstep(
        kToonShadowThreshold - kToonShadowSoftness,
        kToonShadowThreshold + kToonShadowSoftness,
        saturatedNdotL);
}
float ComputeDissolveMask(float3 worldPosition, float2 texcoord)
{
    float3 seed = worldPosition * 3.1f + float3(texcoord, texcoord.x + texcoord.y) * 17.0f;
    return frac(sin(dot(seed, float3(12.9898f, 78.233f, 37.719f))) * 43758.5453f);
}

void ApplyDissolve(float3 worldPosition, float2 texcoord, inout float3 color)
{
    if (gMaterial.dissolveEnabled == 0)
    {
        return;
    }
    float mask = ComputeDissolveMask(worldPosition, texcoord);
    if (mask <= gMaterial.dissolveThreshold)
    {
        discard;
    }
    float edge = 1.0f - smoothstep(gMaterial.dissolveThreshold, gMaterial.dissolveThreshold + max(gMaterial.dissolveEdgeWidth, 0.0001f), mask);
    color = lerp(color, gMaterial.dissolveEdgeColor.rgb, saturate(edge));
}
PixelShaderOutput main(Object3dVertexShaderOutput input)
{
    PixelShaderOutput output;

    float4 transformedUV = mul(float4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform);
    float4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);

    if (textureColor.a < 0.1f)
    {
        discard;
    }

    if (gMaterial.enableLighting != 0)
    {
        float3 N = normalize(input.normal);
        float lightAccumulation = 0.0f;
        float3 spotColorAccumulation = float3(0.0f, 0.0f, 0.0f);
        float spotWeight = 0.0f;

        float3 directionalLightVector = -normalize(gDirectionalLight.direction);
        float directionalNdotL = dot(N, directionalLightVector);
        lightAccumulation += ComputeToonShadowMask(directionalNdotL) * gDirectionalLight.intensity;

        for (uint index = 0; index < gPointLightCount.count; ++index)
        {
            PointLight pointLight = gPointLights[index];
            float3 lightVector = pointLight.position - input.worldPosition;
            float distanceToLight = length(lightVector);
            float3 lightDirection = normalize(lightVector);
            float attenuation = pow(saturate(1.0f - distanceToLight / pointLight.radius), pointLight.decay);
            float NdotL = dot(N, lightDirection);
            lightAccumulation += ComputeToonShadowMask(NdotL) * pointLight.intensity * attenuation;
        }

        for (uint index = 0; index < gSpotLightCount.count; ++index)
        {
            SpotLight spotLight = gSpotLights[index];
            float3 lightVector = spotLight.position - input.worldPosition;
            float distanceToLight = length(lightVector);
            float3 lightDirection = normalize(lightVector);
            float attenuation = pow(saturate(1.0f - distanceToLight / spotLight.distance), spotLight.decay);
            float3 spotDirection = normalize(spotLight.direction);
            float cone = dot(-lightDirection, spotDirection);
            float falloff = saturate((cone - spotLight.cosAngle) / (spotLight.cosFalloffStart - spotLight.cosAngle));
            float NdotL = dot(N, lightDirection);
            float spotPower =
    ComputeToonShadowMask(NdotL)
    * spotLight.intensity
    * attenuation
    * falloff;

            lightAccumulation += spotPower;

            spotColorAccumulation += spotLight.color.rgb * spotPower;

            spotWeight += spotPower;
        }

        for (uint index = 0; index < gAreaLightCount.count; ++index)
        {
            AreaLight areaLight = gAreaLights[index];
            float3 lightVector = areaLight.position - input.worldPosition;
            float distanceToLight = length(lightVector);
            float3 lightDirection = normalize(lightVector);
            float attenuation = pow(saturate(1.0f - distanceToLight / areaLight.radius), areaLight.decay);
            float facing = saturate(dot(normalize(areaLight.normal), -lightDirection));
            float areaScale = areaLight.width * areaLight.height;
            float NdotL = dot(N, lightDirection);
            lightAccumulation += ComputeToonShadowMask(NdotL) * areaLight.intensity * attenuation * facing * areaScale;
        }

        lightAccumulation = min(lightAccumulation, kToonLightIntensityMax);
        float toonBand = step(0.5f, lightAccumulation);
        float shadeIntensity = lerp(kToonShadowStrength, 1.0f, toonBand);

        float3 viewDirection = normalize(input.worldPosition - gCamera.worldPosition);
        float3 reflectedDirection = reflect(viewDirection, N);
        float3 environmentColor = gEnvironmentTexture.Sample(gSampler, reflectedDirection).rgb;

        float3 baseColor = gMaterial.color.rgb * textureColor.rgb;
        float3 litColor = baseColor * shadeIntensity;
        if (spotWeight > 0.0001f)
        {
            float3 spotColor = spotColorAccumulation / spotWeight;

            float blend = saturate(spotWeight) * 0.75f;

            litColor *= lerp(
        float3(1.0f, 1.0f, 1.0f),
        spotColor,
        blend
    );

    // 属性色の輝きを少し加える
            litColor += spotColor * blend * 0.15f;
        }
        litColor += environmentColor * gMaterial.environmentCoefficient;

        output.color.rgb = litColor;
        output.color.a = gMaterial.color.a * textureColor.a;
    }
    else
    {
        output.color = gMaterial.color * textureColor;
    }
    ApplyDissolve(input.worldPosition, transformedUV.xy, output.color.rgb);
    output.color.rgb = ApplyGrayscale(output.color.rgb);
    output.color.rgb = ApplySepia(output.color.rgb);

    return output;
}