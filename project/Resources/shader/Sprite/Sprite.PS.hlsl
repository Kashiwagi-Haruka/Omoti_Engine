#include "Sprite.hlsli"

struct Material
{
    float4 color;

    int enableLighting;

    float portalProgress;
    float portalRotation;
    float portalAspect;

    float4x4 uvTransform;
};

ConstantBuffer<Material> gMaterial : register(b0);

Texture2D gTexture : register(t0);
SamplerState gSampler : register(s0);

struct PixelShaderOutput
{
    float4 color : SV_TARGET0;
};

// UV座標の回転
float2 RotateUV(float2 uv, float angle)
{
    float s;
    float c;

    sincos(angle, s, c);

    return float2(
        uv.x * c - uv.y * s,
        uv.x * s + uv.y * c
    );
}

// ポータル描画
float4 PortalEffect(float2 uv)
{
    float progress = saturate(gMaterial.portalProgress);

    float aspect = gMaterial.portalAspect;

    // UVの中心を原点にする
    float2 centerUV = uv - 0.5f;

    // アスペクト比補正
    centerUV.x *= aspect;

    // 中心からの距離
    float dist = length(centerUV);

    // 画面中央から四隅までの最大距離
    float maxRadius = length(
        float2(0.5f * aspect, 0.5f)
    );

    // 縁のぼかし幅
    float feather = 0.075f;

    // イージング
    float t = smoothstep(0.0f, 1.0f, progress);

    // 円の半径
    float radius = lerp(
        -feather,
        maxRadius + feather,
        t
    );

    // 中心からの角度
    float angle = atan2(
        centerUV.y,
        centerUV.x + 0.000001f
    );

    // 渦巻き状の縁
    float wave = sin(
        angle * 6.0f
        - dist * 9.0f
        - gMaterial.portalRotation * 2.0f
    );

    // 開始時と終了時は歪みをなくす
    float waveStrength =
        0.035f * (4.0f * t * (1.0f - t));

    float maskDist = dist + wave * waveStrength;

    // 円形マスクと縁ぼかし
    float mask = 1.0f - smoothstep(
        radius - feather,
        radius + feather,
        maskDist
    );

    // ポータル画像の回転
    float rotation =
        gMaterial.portalRotation
        + dist * 0.35f;

    float2 rotatedUV = RotateUV(
        centerUV,
        rotation
    );

    // 画像自体もマスクに合わせて拡大
    float imageRadius = max(
        radius + feather + waveStrength,
        0.001f
    );

    float2 portalUV =
        rotatedUV / (imageRadius * 2.0f)
        + 0.5f;

    // テクスチャ取得
    float4 portalColor = gTexture.Sample(
        gSampler,
        saturate(portalUV)
    );

    // 縁の発光
    float edge = 4.0f * mask * (1.0f - mask);

    float3 glowColor = float3(
        0.65f,
        0.25f,
        1.0f
    );

    portalColor.rgb += glowColor * edge * 0.6f;

    // 円形マスクを透明度に使用
    // 全画面を確実に覆うため画像のAlphaには依存しない
    portalColor.a = mask;

    return portalColor;
}

PixelShaderOutput main(VertexShaderOutput input)
{
    PixelShaderOutput output;

    // ポータルエフェクト
    if (gMaterial.portalProgress >= 0.0f)
    {
        output.color = PortalEffect(input.texcoord);

        return output;
    }

    // 通常のSprite描画
    float4 transformedUV = mul(
        float4(input.texcoord, 0.0f, 1.0f),
        gMaterial.uvTransform
    );

    float4 texColor = gTexture.Sample(
        gSampler,
        transformedUV.xy
    );

    output.color = gMaterial.color * texColor;

    return output;
}