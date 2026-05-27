
struct VSInput
{
    float2 inPosition;
    float4 inColour;
};

struct VSOutput
{
    float4 position : SV_Position;
    float pointSize : SV_PointSize;
    float3 fragColour : COLOR0;
};

struct PSInput
{
    float4 position : SV_POSITION;
    float3 fragColour : COLOR0;
    float2 pointCoord : SV_PointCoord;
};

[shader("vertex")]
VSOutput vertMain(VSInput input)
{
    VSOutput output;
    output.pointSize = 14.0f;
    output.position = float4(input.inPosition, 1.0f, 1.0f);
    output.fragColour = input.inColour.rgb;
    return output;
}

[shader("fragment")]
float4 fragMain(PSInput input) : SV_TARGET
{
    float2 coord = input.pointCoord - float2(0.5f);
    return float4(input.fragColour, 0.5f - length(coord));
}

