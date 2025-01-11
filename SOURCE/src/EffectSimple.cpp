#include "pch.h"
#include "EffectSimple.h"
#include "Texture.h"

namespace dae
{
	EffectSimple::EffectSimple(ID3D11Device* pDevice, const std::wstring& assetPath) :
		EffectBase(pDevice, assetPath)
	{
		//Get Texture2D's
		m_pDiffuseMapVariable = m_pEffect->GetVariableByName("gDiffuseMap")->AsShaderResource();
		if (!m_pDiffuseMapVariable->IsValid())
			std::wcout << L"m_pMatWorldViewProjVariable is not valid\n";
	}
	EffectSimple::~EffectSimple()
	{
		m_pDiffuseMapVariable->Release();
	}
	void EffectSimple::SetDiffuseMap(Texture* pTexture)
	{
		m_pDiffuseMapVariable->SetResource(pTexture->GetSRV());
	}
}
