cbuffer Transforms : register(b0)
{
    float4x4 mvp;
};

struct VSOutput
{
    float2 uv       : TEXCOORD;
    float4 position : SV_POSITION;  
};

VSOutput main(float3 position : POSITION, float2 uv : TEXCOORD)
{
    VSOutput output;
    output.position = mul(float4(position, 1.0f), mvp);
    output.uv = uv;
    return output;
}
