Texture2D tex : register(t0);
SamplerState samp : register(s0);

cbuffer Uniforms : register(b0)
{
    matrix mvp;
    matrix world;
    
    float ID;
    float3 pad0;

    float2 iResolution;
    float iTime;
    float pad1;

    float3 camPos;
    float pad2;
    
    float4 flushColor;
};

struct PS_INPUT
{
    float2 uv : TEXCOORD0;
    float3 worldPos : TEXCOORD2;
    float4 pos : SV_POSITION;
    float id : TEXCOORD1;
    float faceID : TEXCOORD3;
    float lighting : TEXCOORD4;
};

#define lightDir float3(0.0f, -1.0f, 0.1f)
#define ambientLighting float(0.2f)
#define GAMMA 2.2f

#define UPAXIS float3(0.0f, 1.0f, 0.0f)
#define LEFTAXIS float3(1.0f, 0.0f, 0.0f)
#define FRONTAXIS float3(0.0f, 0.0f, 1.0f)

#define FOGSTART 30.f
#define FOGEND 50.f

float4 main(PS_INPUT input) : SV_TARGET
{
    float2 uv = input.uv;
    float aspect = iResolution.x / iResolution.y;
    
    float id = input.id;
    
    float3 normV = normalize(cross(ddx(input.worldPos), ddy(input.worldPos)));
    float3 dirV = normalize(-lightDir);
    float lighting = saturate(dot(dirV, normV));
    lighting = lighting * (1.0f - ambientLighting) + ambientLighting;
    
    float2 zoomed = uv / 32;
    
    float col = (id - 1) % (512 / 16);
    float row = input.faceID;
    
    float2 tileUV = uv;
    // && (int)input.worldPos.x % 3 == 0
    if (input.faceID == 4.0f)
    {
        uv.x = 1.0 - uv.x;
    }
    
    float2 offset = float2(
        col * (16.0 / 512.0),
        row * (16.0 / 512.0)
    );

    float2 atlasUV = tileUV * (16.0 / 512.0) + offset;
    
    float4 color = tex.Sample(samp, atlasUV).rgba * lighting;
    
    if (color.a == 0.0f)
    {
        discard;
    }
    
    color = pow(color, 1.0 / GAMMA);
    
    color = lerp(color, float4(0, 0, 0, 1), input.lighting * 0.25);
    
    float3 diff = camPos - input.worldPos;
    float dist = dot(diff, diff);
    
    
    float fog = saturate((dist - (FOGSTART * FOGSTART)) / ((FOGEND * FOGEND) - (FOGSTART * FOGSTART)));
    color = float4(lerp(color.rgb, flushColor.rgb, fog), 1);
    
    return float4(color.rgb, 1.0f);
}