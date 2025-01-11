float4x4 gWorldViewProj : WORLD_VIEW_PROJECTION;
float4x4 gWorldMatrix : WORLD;
float3 gCameraPos : CAMERA;
SamplerState gDiffuseSamplerState : DIFFUSE_SAMPLER_STATE;
RasterizerState gRasterizerState: RASTERIZER_STATE;

Texture2D gDiffuseMap : DiffuseMap;
Texture2D gNormalMap : NormalMap;
Texture2D gSpecularMap : SpecularMap;
Texture2D gGlossinessMap : GlossinessMap;

static float3 gLightDirection = float3(0.577f, -0.577f, 0.577f);
static double PI = 3.141592653589793115997963468544185161590576171875;
static float gLightIntensity = 7.f;
static float gShininess = 25.f;
static float3 gAmbientColor = float3(0.025f, 0.025f, 0.025f);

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
    float4 WorldPosition : WORLDPOSITION;
    float3 Color : COLOR;
    float2 UV : TEXCOORD;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
};

//--------------------
// Vertex Shader
//--------------------
VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output = (VS_OUTPUT) 0;
    output.Position = mul(float4(input.Position, 1.f), gWorldViewProj);
    output.WorldPosition = mul(float4(input.Position, 1.f), gWorldMatrix);
    output.Color = input.Color;
    output.UV = input.UV;
    output.normal = mul(input.normal, (float3x3) gWorldMatrix);
    output.tangent = mul(input.tangent, (float3x3) gWorldMatrix);
    return output;
}

SamplerState samplePoint
{
    Filter = MIN_MAG_MIP_POINT;
    AddressU = Wrap; //or Mirror, Clamp, Border 
    AddressV = Wrap; //or Mirror, Clamp, Border
};

SamplerState sampleLinear
{
    Filter = MIN_MAG_MIP_LINEAR;
    AddressU = Wrap; //or Mirror, Clamp, Border 
    AddressV = Wrap; //or Mirror, Clamp, Border
};

SamplerState sampleAnisotropic
{
    Filter = ANISOTROPIC;
    AddressU = Wrap; //or Mirror, Clamp, Border 
    AddressV = Wrap; //or Mirror, Clamp, Border
};

//--------------------
// Pixel Shaders
//--------------------
float3 CalcNormal(in VS_OUTPUT input)
{
    float3 biNormal = cross(input.normal, input.tangent);
    float4x4 tangentSpaceAxis = float4x4(
        input.tangent.x, input.tangent.y, input.tangent.z, 0.0,
        biNormal.x, biNormal.y, biNormal.z, 0.0,
        input.normal.x, input.normal.y, input.normal.z, 0.0,
        0.0f, 0.0f, 0.0f, 0.0f
    );
    float3 normal = gNormalMap.Sample(samplePoint, input.UV).xyz; //x,y: 0->1 z: 0.5->1
    normal = (2.f * normal) - 1.f; //x,y: -1->1 z: 0->1
    normal = mul(normalize(normal), (float3x3) tangentSpaceAxis);
    return normal;
}

float CalcObservedArea(float3 normal)
{
    return max(0.f, dot(-gLightDirection, normal));
}

/**
 * \param kd Diffuse Reflection Coefficient
 * \param cd Diffuse Color
 * \return Lambert Diffuse Color
 */
float3 Lambert(float kd, float3 cd)
{
    return (kd * cd) / float(PI); //divide by PI for equal distribution over the hemisphere
}

/**
 * \param ks Specular Reflection Coefficient
 * \param exp Phong Exponent
 * \param specularColor
 * \param l Incoming (incident) Light Direction
 * \param v View Direction
 * \param n Normal of the Surface
 * \return Phong Specular Color
 */
float3 Phong(float ks, float exp, float3 specularColor, float3 l, float3 v, float3 n)
{
    float3 reflection = reflect(l, n); // l - 2 * dot(n, l) * n;
    float dotResult = max(0.f, dot(reflection, v));
    return specularColor * ks * pow(dotResult, exp);
}

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    float3 normal = CalcNormal(input);
    
    float observedArea = CalcObservedArea(normal);
    
    float kd = 0.7f;
    float3 pixelColor = gDiffuseMap.Sample(gDiffuseSamplerState, input.UV).rgb;
    float3 diffuse = Lambert(kd, pixelColor);
    
    float ks = 1 - kd;
    float3 specularColor = gSpecularMap.Sample(samplePoint, input.UV).rgb;
    float glossiness = gShininess * gGlossinessMap.Sample(samplePoint, input.UV).r;
    float3 invViewDirection = normalize(gCameraPos.xyz - input.WorldPosition.xyz);
    float3 specular = Phong(ks, glossiness, specularColor, gLightDirection, invViewDirection, normal);
    
    float3 BRDF = diffuse + specular + gAmbientColor;
    
    float3 glossinessVec = { glossiness, glossiness, glossiness };
    float3 observedAreaVec = { observedArea, observedArea, observedArea };
    
    //return float4(pixelColor, 1.f);
    return float4(gLightIntensity * BRDF * observedArea, 1.f);
}

BlendState gBlendState
{
    //default
};

DepthStencilState gDepthStencilState
{
    //default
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
