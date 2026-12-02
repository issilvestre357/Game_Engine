Texture2D       colorTexture : register(t0);
SamplerState    colorSampler : register(s0);

float4 main(float2 uv : TEXCOORD) : SV_TARGET
{
    return colorTexture.Sample(colorSampler, uv);
}