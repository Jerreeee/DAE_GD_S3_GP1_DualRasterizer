#pragma once
#include "EffectBase.h"

struct ID3DX11Effect;
struct ID3D11Device;

namespace dae
{
	class Texture;

	class EffectAdvanced final : public EffectBase
	{
	public:
		EffectAdvanced(ID3D11Device* pDevice, const std::wstring& assetPath);
		virtual ~EffectAdvanced() override;

		void SetWorldVariable(const float* pData);
		void SetCameraPosVariable(const float* pData);
		void SetDiffuseMap(Texture* pTexture);
		void SetNormalMap(Texture* pTexture);
		void SetSpecularMap(Texture* pTexture);
		void SetGlossinessMap(Texture* pTexture);
	private:
		ID3DX11EffectMatrixVariable* m_pMatWorldVariable{};
		ID3DX11EffectVectorVariable* m_pCameraPosVariable{};
		ID3DX11EffectShaderResourceVariable* m_pDiffuseMapVariable{};
		ID3DX11EffectShaderResourceVariable* m_pNormalMapVariable{};
		ID3DX11EffectShaderResourceVariable* m_pSpecularMapVariable{};
		ID3DX11EffectShaderResourceVariable* m_pGlossinessMapVariable{};
	};
}