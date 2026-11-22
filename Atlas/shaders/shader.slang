struct VSInput
{
    float2 position;
    float3 color;
};

struct UniformBuffer
{
    float4x4 viewProjection;
    float4x4 projection;
    float4x4 view;
    float3   position;
};
ConstantBuffer<UniformBuffer> ubo;

struct VSOutput
{
    float4 position : SV_Position;
    float3 color;
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    VSOutput output;

    output.position = mul(ubo.projection, mul(ubo.view, mul(ubo.viewProjection, float4(input.position, 0.0, 1.0))));
    output.color    = input.color;

    return output;
}

[shader("fragment")]
float4 fragMain(VSOutput vertexInput) : SV_Target
{
    return float4(vertexInput.color, 1.0);
}
