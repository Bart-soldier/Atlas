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
ConstantBuffer<UniformBuffer> ubo;

struct VSOutput
{
    float4 v_Position : SV_Position;
    float4 v_Color;
    float2 v_TexCoord;
    float  v_TilingFactor;
    uint   v_TexIndex;
    int    v_EntityID;
};

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    VSOutput output;

    output.v_Color        = input.a_Color;
    output.v_TexCoord     = input.a_TexCoord;
    output.v_TilingFactor = input.a_TilingFactor;
    output.v_TexIndex     = input.a_TexIndex;

    output.v_EntityID     = input.a_EntityID;

    output.v_Position = mul(ubo.viewProjection, float4(input.a_Position, 1.0));

    return output;
}

Sampler2D texture;

[shader("fragment")]
float4 fragMain(VSOutput vertexInput) : SV_Target
{
    float4 texColor = vertexInput.v_Color * texture.Sample(vertexInput.v_TexCoord * vertexInput.v_TilingFactor);

    if (texColor.a == 0.0)
    {
        discard;
    }

    return texColor;
}
