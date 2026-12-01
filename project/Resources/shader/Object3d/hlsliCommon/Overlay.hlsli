#ifndef OVERLAY_HLSLI
#define OVERLAY_HLSLI

// Object3d::OverlayBlendMode と番号をそろえる。
static const int kOverlayBlendNormal = 0;
static const int kOverlayBlendAdd = 1;
static const int kOverlayBlendSubtract = 2;
static const int kOverlayBlendMultiply = 3;
static const int kOverlayBlendScreen = 4;

float2 CalculateOverlayUV(float2 meshUV, float2 center, float2 size)
{
    return (meshUV - center) / max(size, float2(0.0001f, 0.0001f))
         + 0.5f;
}

float CalculateOverlayBounds(float2 uv)
{
    return (
        uv.x >= 0.0f && uv.x <= 1.0f &&
        uv.y >= 0.0f && uv.y <= 1.0f
    ) ? 1.0f : 0.0f;
}

float3 BlendOverlay(
    float3 baseColor,
    float4 overlayColor,
    float mask,
    float opacity,
    int blendMode)
{
    float3 blendedColor;

    switch (blendMode)
    {
        case kOverlayBlendAdd:
            blendedColor = baseColor + overlayColor.rgb;
            break;
        case kOverlayBlendSubtract:
            blendedColor = max(baseColor - overlayColor.rgb, 0.0f);
            break;
        case kOverlayBlendMultiply:
            blendedColor = baseColor * overlayColor.rgb;
            break;
        case kOverlayBlendScreen:
            blendedColor =
            1.0f - (1.0f - baseColor) * (1.0f - overlayColor.rgb);
            break;
        case kOverlayBlendNormal:
        default:
            blendedColor = overlayColor.rgb;
            break;
    }

    float weight = saturate(overlayColor.a * mask * opacity);
    return lerp(baseColor, blendedColor, weight);
}

#endif