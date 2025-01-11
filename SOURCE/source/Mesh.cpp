#include "pch.h"
#include "Mesh.h"
#include <assert.h>
#include "Texture.h"
#include "EffectAdvanced.h"
#include "EffectSimple.h"
#include "Utils.h"

namespace dae
{
	Mesh::Mesh(ID3D11Device* pDevice, InitData&& data) :
		m_RenderMethod{ data.renderMethod },
		m_MaterialType{ data.materialType },
		m_WorldMatrix{ data.worldMatrix },
		m_Vertices{ std::move(data.vertices) },
		m_Indices{ std::move(data.indices) }
	{
		if (!pDevice)
			return;

		//#####################
		// CPU Init
		//#####################
		//Allocate enough memory for CPU vertices
		m_ScreenProjVertices.resize(m_Vertices.size());
		switch (data.materialType)
		{
		case Material::Type::DiffuseMapOnly:
			m_pDiffuseMap = Texture::LoadFromFile(pDevice, data.diffuseMapFilePath);
			break;
		case Material::Type::AllMaps:
			m_pDiffuseMap = Texture::LoadFromFile(pDevice, data.diffuseMapFilePath);
			m_pNormalMap = Texture::LoadFromFile(pDevice, data.normalMapFilePath);
			m_pSpecularMap = Texture::LoadFromFile(pDevice, data.specularMapFilePath);
			m_pGlossinessMap = Texture::LoadFromFile(pDevice, data.glossinessMapFilePath);
			break;
		}

		//#####################
		// GPU Init
		//#####################
		//Create effect based on material type
		switch (data.materialType)
		{
		case Material::Type::DiffuseMapOnly:
		{
			m_pEffect = new EffectSimple(pDevice, L"Resources/SimpleShader.fx");
			EffectSimple* pEffectSimple = static_cast<EffectSimple*>(m_pEffect);
			pEffectSimple->SetDiffuseMap(m_pDiffuseMap);
			break;
		}
		case Material::Type::AllMaps: default:
		{
			m_pEffect = new EffectAdvanced(pDevice, L"Resources/AdvancedShader.fx");
			EffectAdvanced* pEffectAdvanced = static_cast<EffectAdvanced*>(m_pEffect);
			pEffectAdvanced->SetDiffuseMap(m_pDiffuseMap);
			pEffectAdvanced->SetNormalMap(m_pNormalMap);
			pEffectAdvanced->SetSpecularMap(m_pSpecularMap);
			pEffectAdvanced->SetGlossinessMap(m_pGlossinessMap);
			break;
		}
		}

		//Create vertex layout
		static constexpr uint32_t numElements{ 5 };
		D3D11_INPUT_ELEMENT_DESC vertexDesc[numElements]{};

		vertexDesc[0].SemanticName = "POSITION";
		vertexDesc[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		vertexDesc[0].AlignedByteOffset = 0;
		vertexDesc[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

		vertexDesc[1].SemanticName = "COLOR";
		vertexDesc[1].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		vertexDesc[1].AlignedByteOffset = 12;
		vertexDesc[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

		vertexDesc[2].SemanticName = "TEXCOORD";
		vertexDesc[2].Format = DXGI_FORMAT_R32G32_FLOAT;
		vertexDesc[2].AlignedByteOffset = 24;
		vertexDesc[2].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

		vertexDesc[3].SemanticName = "NORMAL";
		vertexDesc[3].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		vertexDesc[3].AlignedByteOffset = 32;
		vertexDesc[3].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

		vertexDesc[4].SemanticName = "TANGENT";
		vertexDesc[4].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		vertexDesc[4].AlignedByteOffset = 44;
		vertexDesc[4].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

		//Create vertex buffer
		D3D11_BUFFER_DESC bd{};
		bd.Usage = D3D11_USAGE_IMMUTABLE;
		bd.ByteWidth = sizeof(VertexIn) * static_cast<uint32_t>(m_Vertices.size());
		bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
		bd.CPUAccessFlags = 0;
		bd.MiscFlags = 0;

		D3D11_SUBRESOURCE_DATA initData{};
		initData.pSysMem = m_Vertices.data();
		HRESULT result = pDevice->CreateBuffer(&bd, &initData, &m_pVertexBuffer);
		if (FAILED(result))
			return;

		//Create Input Layout
		D3DX11_PASS_DESC passDesc{};
		m_pEffect->GetTechnique()->GetPassByIndex(0)->GetDesc(&passDesc);
		result = pDevice->CreateInputLayout(
			vertexDesc,
			numElements,
			passDesc.pIAInputSignature,
			passDesc.IAInputSignatureSize,
			&m_pInputLayout
		);

		if (FAILED(result))
			assert(false); //or return

		//Create index buffer
		m_NumIndices = static_cast<uint32_t>(m_Indices.size());
		bd.Usage = D3D11_USAGE_IMMUTABLE;
		bd.ByteWidth = sizeof(uint32_t) * m_NumIndices;
		bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
		bd.CPUAccessFlags = 0;
		bd.MiscFlags = 0;
		initData.pSysMem = m_Indices.data();
		result = pDevice->CreateBuffer(&bd, &initData, &m_pIndexBuffer);
		if (FAILED(result))
			return;
	}

	Mesh::~Mesh()
	{
		delete m_pEffect;
		if (m_pDiffuseMap)
			delete m_pDiffuseMap;
		if (m_pNormalMap)
			delete m_pNormalMap;
		if (m_pSpecularMap)
			delete m_pSpecularMap;
		if (m_pGlossinessMap)
			delete m_pGlossinessMap;

		m_pVertexBuffer->Release();
		m_pIndexBuffer->Release();
		m_pInputLayout->Release();
	}

	Material Mesh::GetMaterial() const
	{
		return Material{
			m_MaterialType,
			m_pDiffuseMap,
			m_pNormalMap,
			m_pSpecularMap,
			m_pGlossinessMap
		};
	}

	void Mesh::RenderGPU(ID3D11DeviceContext* pDeviceContext, const Matrix& viewProjMat, const Vector3& cameraPos, SamplerState diffuseSamplerState, CullMode cullMode) const
	{
		if (!m_Visible || m_RenderMethod == RasterizerMethod::CPURasterizer)
			return;

		//1. Set Primitive Topology
		pDeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		
		//2. Set Input Layout
		pDeviceContext->IASetInputLayout(m_pInputLayout);
		
		//3. Set VertexBuffer
		constexpr UINT stride = sizeof(VertexIn);
		constexpr UINT offset = 0;
		pDeviceContext->IASetVertexBuffers(0, 1, &m_pVertexBuffer, &stride, &offset);
		
		//4. Set Index Buffer
		pDeviceContext->IASetIndexBuffer(m_pIndexBuffer, DXGI_FORMAT_R32_UINT, 0);

		//5. Update shader variables
		//WorldViewProjection matrix
		Matrix worldViewProjMat = m_WorldMatrix * viewProjMat;
		float* pWorldViewProjMatData = reinterpret_cast<float*>(&worldViewProjMat);
		m_pEffect->SetWorldViewProjData(pWorldViewProjMatData);
		if (m_MaterialType == Material::Type::AllMaps)
		{
			EffectAdvanced* pAdvancedEffect = static_cast<EffectAdvanced*>(m_pEffect);
			//World matrix
			const float* pWorldMatData = reinterpret_cast<const float*>(&m_WorldMatrix);
			pAdvancedEffect->SetWorldVariable(pWorldMatData);
			//Camera pos
			const float* pCameraPosData = reinterpret_cast<const float*>(&cameraPos);
			pAdvancedEffect->SetCameraPosVariable(pCameraPosData);
		}
		//Diffuse Sampler state
		m_pEffect->SetDiffuseSamplerState(diffuseSamplerState);
		//CullMode
		m_pEffect->SetCullMode(cullMode);

		//6. Draw
		D3DX11_TECHNIQUE_DESC techDesc{};
		m_pEffect->GetTechnique()->GetDesc(&techDesc);
		for (UINT p = 0; p < techDesc.Passes; ++p)
		{
			m_pEffect->GetTechnique()->GetPassByIndex(p)->Apply(0, pDeviceContext);
			pDeviceContext->DrawIndexed(m_NumIndices, 0, 0);
		}
	}
}
