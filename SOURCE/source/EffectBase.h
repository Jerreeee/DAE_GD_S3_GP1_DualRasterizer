#pragma once
#include <string>
#include <vector>

class ID3DX11Effect;
class ID3D11Device;

namespace dae
{
	class Texture;

	class EffectBase
	{
	public:
		static std::vector<std::string> s_SamplerStateNames;
		enum class SamplerState
		{
			Point, Linear, Anisotropic, Count
		};

		EffectBase(ID3D11Device* pDevice, const std::wstring& assetPath);
		virtual ~EffectBase();

		static ID3DX11Effect* LoadEffect(ID3D11Device* pDevice, const std::wstring& assetPath);

		ID3DX11EffectTechnique* GetTechnique() const;
		ID3DX11Effect* GetEffect() const;
		void SetWorldViewProjVariable(const float* pData);
		void SetDiffuseSamplerStateVariable(SamplerState state);
	protected:
		ID3DX11Effect* m_pEffect{};
		ID3DX11EffectTechnique* m_pTechnique{};

		ID3DX11EffectMatrixVariable* m_pMatWorldViewProjVariable{};
		SamplerState m_SamplerState{ SamplerState::Point };
		ID3D11SamplerState* m_pSamplerPoint{};
		ID3D11SamplerState* m_pSamplerLineair{};
		ID3D11SamplerState* m_pSamplerAnisotropic{};
		ID3DX11EffectSamplerVariable* m_pDiffuseSamplerStateVariable{};
	};
}