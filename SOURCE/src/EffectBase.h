#pragma once
#include <string>
#include <vector>
#include "DataTypes.h"

struct ID3DX11Effect;
struct ID3D11Device;

namespace dae
{
	class Texture;

	class EffectBase
	{
	public:
		EffectBase(ID3D11Device* pDevice, const std::wstring& assetPath);
		virtual ~EffectBase();

		static ID3DX11Effect* LoadEffect(ID3D11Device* pDevice, const std::wstring& assetPath);

		ID3DX11EffectTechnique* GetTechnique() const;
		ID3DX11Effect* GetEffect() const;
		void SetWorldViewProjData(const float* pData);
		void SetDiffuseSamplerState(SamplerState state);
		void SetCullMode(CullMode cullMode);
	protected:
		ID3DX11Effect* m_pEffect{};
		ID3DX11EffectTechnique* m_pTechnique{};

		ID3DX11EffectMatrixVariable* m_pMatWorldViewProjVariable{};
		SamplerState m_SamplerState{ SamplerState::Point };
		ID3D11SamplerState* m_pSamplerPoint{};
		ID3D11SamplerState* m_pSamplerLineair{};
		ID3D11SamplerState* m_pSamplerAnisotropic{};
		ID3DX11EffectSamplerVariable* m_pDiffuseSamplerStateVariable{};
		ID3D11RasterizerState* m_pRasterizerStateCullBack{};
		ID3D11RasterizerState* m_pRasterizerStateCullFront{};
		ID3D11RasterizerState* m_pRasterizerStateCullNone{};
		ID3DX11EffectRasterizerVariable* m_pRasterizerStateVariable{};
	};
}