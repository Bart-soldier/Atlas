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
    float4x4 u_ViewProjection;
    float4x4 u_Projection;
    float4x4 u_View;
    float4   u_Position;
};
ConstantBuffer<UniformBuffer> Camera;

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

    output.v_Position = mul(Camera.u_ViewProjection, float4(input.a_Position, 1.0));

    return output;
}

struct PSOutput
{
    float4 Color    : SV_Target0;
    int    EntityID : SV_Target1;
};

Sampler2D u_Textures[32];

[shader("fragment")]
PSOutput fragMain(VSOutput vertexInput)
{
    float4 texColor = vertexInput.v_Color * u_Textures[vertexInput.v_TexIndex].Sample(vertexInput.v_TexCoord * vertexInput.v_TilingFactor);

    if (texColor.a == 0.0 && vertexInput.v_EntityID > 0)
    {
        discard;
    }

    PSOutput output;
    output.Color    = texColor;
    output.EntityID = vertexInput.v_EntityID;
    return output;
}
