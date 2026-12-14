#include "Sprite.hlsli"

struct Material
{
    float4 color;
    int lightType;
    float4x4 uvTransform;

};

ConstantBuffer<Material> gMaterial : register(b0);
Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);

struct PixelShaderOutput
{
    float4 color : SV_TARGET0;
};
float SampleGlyph(float2 uv)
{
    if (any(uv < 0.0f) || any(uv > 1.0f))
    {
        return 0.0f;
    }

    return gTexture.SampleLevel(gSampler, uv, 0).r;
}

float GaussianShadow(float2 uv, float2 texelSize)
{
    static const float weights[5] =
    {
        1.0f, 4.0f, 6.0f, 4.0f, 1.0f
    };

    float result = 0.0f;

    [unroll]
    for (int y = -2; y <= 2; ++y)
    {
        [unroll]
        for (int x = -2; x <= 2; ++x)
        {
            float2 offset =
                float2(x, y) * texelSize * 1.5f;

            float weight =
                weights[x + 2] * weights[y + 2];

            result += SampleGlyph(uv + offset) * weight;
        }
    }

    return result / 256.0f;
}
PixelShaderOutput main(VertexShaderOutput input)
{
    PixelShaderOutput output;

    uint width;
    uint height;
    gTexture.GetDimensions(width, height);

    float2 texelSize = 1.0f / float2(width, height);

    float2 uv = mul(
        float4(input.texcoord, 0.0f, 1.0f),
        gMaterial.uvTransform).xy;

    float alpha = SampleGlyph(uv) * gMaterial.color.a;

    float2 shadowOffset = float2(3.0f, 5.0f);

    float4 shadowColor =
        float4(0.0f, 0.06f, 0.09f, 0.75f);

    float shadow = GaussianShadow(
        uv - shadowOffset * texelSize,
        texelSize);

    float shadowAlpha =
        shadow * shadowColor.a * gMaterial.color.a;

    float finalAlpha =
        alpha + shadowAlpha * (1.0f - alpha);

    if (finalAlpha <= 0.001f)
    {
        discard;
    }

    float3 finalColor =
        (gMaterial.color.rgb * alpha +
         shadowColor.rgb * shadowAlpha * (1.0f - alpha))
        / finalAlpha;

    output.color = float4(finalColor, finalAlpha);

    return output;
}