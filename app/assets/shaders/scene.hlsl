struct VertexInput {
    float2 position : TEXCOORD0;
    float2 uv : TEXCOORD1;
    float4 rect : TEXCOORD2;
    float4 uvRect : TEXCOORD3;
    float4 color : TEXCOORD4;
};

struct VertexOutput {
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
    float4 color : TEXCOORD1;
};

VertexOutput VSMain(VertexInput input) {
    VertexOutput output;
    output.position = float4(lerp(input.rect.xy, input.rect.zw, input.position), 0.0, 1.0);
    output.uv = lerp(input.uvRect.xy, input.uvRect.zw, input.uv);
    output.color = input.color;
    return output;
}

Texture2D<float4> atlas : register(t0, space2);
SamplerState atlasSampler : register(s0, space2);

float4 PSMain(VertexOutput input) : SV_Target0 {
    return atlas.Sample(atlasSampler, input.uv) * input.color;
}
