#pragma once
#include "Vector3.h"
#include "EffectBase.h"
#include "DataTypes.h"

namespace dae
{
	class EffectBase;
	class Texture;
	struct Camera;

	class Mesh final
	{
	public:
		enum class RasterizerMethod
		{
			CPURasterizer, DirectXRasterizer, Both
		};

		struct InitData
		{
			RasterizerMethod renderMethod{ RasterizerMethod::Both };
			Material::Type materialType{};
			Matrix worldMatrix{};
			std::vector<VertexIn> vertices{};
			std::vector<uint32_t> indices{};
			std::string diffuseMapFilePath{};
			std::string normalMapFilePath{};
			std::string specularMapFilePath{};
			std::string glossinessMapFilePath{};
		};

		Mesh(ID3D11Device* pDevice, InitData&& data);
		~Mesh();

		Material GetMaterial() const;
		void RenderGPU(ID3D11DeviceContext* pDeviceContext, const Matrix& viewProjMat, const Vector3& cameraPos, SamplerState diffuseSamplerState, CullMode cullMode) const;
	
	public:
		/* Public so all data members can be accessed from Renderer
		same as with the CPU rasterizer where the Mesh was a struct with everything public */
		RasterizerMethod m_RenderMethod{};
		Material::Type m_MaterialType{};
		Matrix m_WorldMatrix{};
		bool m_Visible{ true };

		//CPU Rasterizer
		std::vector<VertexIn> m_Vertices{};
		std::vector<uint32_t> m_Indices{};
		std::vector<ScreenProjVertex> m_ScreenProjVertices{};

	private:
		Texture* m_pDiffuseMap{};
		Texture* m_pNormalMap{};
		Texture* m_pSpecularMap{};
		Texture* m_pGlossinessMap{};

		//DirectX Rasterizer
		uint32_t m_NumIndices{};
		ID3D11Buffer* m_pVertexBuffer{};
		ID3D11Buffer* m_pIndexBuffer{};
		ID3D11InputLayout* m_pInputLayout{};
		EffectBase *m_pEffect{};
	};
}
