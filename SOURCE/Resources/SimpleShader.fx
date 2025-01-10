float4x4 gWorldViewProj : WorldViewProjection;
SamplerState gDiffuseSamplerState : DiffuseSamplerState;

Texture2D gDiffuseMap : DiffuseMap;

//--------------------
// Input Output Structs
//--------------------
struct VS_INPUT
{
    float3 Position : POSITION;
    float3 Color : COLOR;
    float2 UV : TEXCOORD;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
};

struct VS_OUTPUT
{
    float4 Position : SV_Position;
    float3 Color : COLOR;
    float2 UV : TEXCOORD;
};

//--------------------
// Vertex Shader
//--------------------
VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output = (VS_OUTPUT) 0;
    output.Position = mul(float4(input.Position, 1.f), gWorldViewProj);
    output.Color = input.Color;
    output.UV = input.UV;
    return output;
}

SamplerState samplePoint
{
    Filter = MIN_MAG_MIP_POINT;
    AddressU = Wrap; //or Mirror, Clamp, Border 
    AddressV = Wrap; //or Mirror, Clamp, Border
};

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    return gDiffuseMap.Sample(gDiffuseSamplerState, input.UV);
}

RasterizerState gRasterizerState
{
    CullMode = none;
};

BlendState gBlendState
{
    BlendEnable[0] = true;
    SrcBlend = src_alpha;
    DestBlend = inv_src_alpha;
    BlendOp = add; //default
    SrcBlendAlpha = zero;
    DestBlendAlpha = zero; //default
    BlendOpAlpha = add; //default
    RenderTargetWriteMask[0] = 0xF;
};

DepthStencilState gDepthStencilState
{
    DepthEnable = true;
    DepthWriteMask = zero;
    DepthFunc = less;
    StencilEnable = false;
};

//--------------------
// Techniques
//--------------------
technique11 DefaultTechnique
{
    pass P0
    {
        SetRasterizerState(gRasterizerState);
        SetDepthStencilState(gDepthStencilState, 0);
        SetBlendState(gBlendState, float4(0.f, 0.f, 0.f, 0.f), 0xFFFFFFFF);
        SetVertexShader( CompileShader(vs_5_0, VS() ) );
        SetGeometryShader(NULL);
        SetPixelShader(CompileShader(ps_5_0, PS()));
    }
}
