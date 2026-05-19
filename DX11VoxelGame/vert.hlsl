cbuffer Uniforms : register(b0)
{
    matrix mvp;
    matrix world;
    
    float ID;
    float3 pad;

    float2 iResolution;
    float iTime;
    float padding;

    float4 flushColor;
};

struct VS_INPUT
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD0;
    float id : TEXCOORD2;
    float faceID : TEXCOORD3;
    float lighting : TEXCOORD4;
};

struct VS_OUTPUT
{
    float2 uv : TEXCOORD0;
    float3 worldPos : TEXCOORD1;
    float4 pos : SV_POSITION;
    float id : TEXCOORD2;
    float faceID : TEXCOORD3;
    float lighting : TEXCOORD4;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;
    
    float4 worldPos = mul(float4(input.pos, 1.0f), world);
    float4 pos = float4(input.pos, 1.0f);

    output.pos = mul(pos, mvp);
    output.worldPos = worldPos.xyz;
    output.uv = input.uv;
    output.id = input.id;
    output.faceID = input.faceID;
    output.lighting = input.lighting;
    
    return output;
}