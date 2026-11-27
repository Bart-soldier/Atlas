struct VSInput
{
    float3 a_Position;
    float4 a_Color;
    float2 a_TexCoord;
    uint   a_TexIndex;
    float  a_TilingFactor;
    int    a_EntityID;
};

struct UniformBuffer
{
    float4x4 viewProjection;
    float4x4 projection;
    float4x4 view;
    float4   position;
};
[[vk::binding(0, 0)]]
ConstantBuffer<UniformBuffer> ubo;

struct VSOutput
{
    float4 v_Position : SV_Position;
    float4 v_Color;
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    VSOutput output;

    output.v_Position = mul(ubo.viewProjection, float4(input.a_Position, 1.0));
    output.v_Color    = input.a_Color;

    return output;
}

[shader("fragment")]
float4 fragMain(VSOutput vertexInput) : SV_Target
{
    return vertexInput.v_Color;
}
