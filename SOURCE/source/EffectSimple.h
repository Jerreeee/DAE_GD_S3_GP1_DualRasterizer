#pragma once
#include "EffectBase.h"

class ID3DX11Effect;
class ID3D11Device;

namespace dae
{
	class Texture;

	class EffectSimple final : public EffectBase
	{
	public:
		EffectSimple(ID3D11Device* pDevice, const std::wstring& assetPath);
		virtual ~EffectSimple() override;

		void SetDiffuseMap(Texture* pTexture);
	private:
		ID3DX11EffectShaderResourceVariable* m_pDiffuseMapVariable{};
	};
}