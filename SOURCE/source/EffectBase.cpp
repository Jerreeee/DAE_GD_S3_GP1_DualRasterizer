#include "pch.h"
#include "EffectBase.h"
#include "Texture.h"
#include <cassert>

namespace dae
{
	std::vector<std::string> EffectBase::s_SamplerStateNames{ "Point", "Linear", "Anisotropic" };

	EffectBase::EffectBase(ID3D11Device* pDevice, const std::wstring& assetPath) :
		m_pEffect{ LoadEffect(pDevice, assetPath) }
	{
        //Get Technique
        m_pTechnique = m_pEffect->GetTechniqueByName("DefaultTechnique");
        if (!m_pTechnique->IsValid())
            std::wcout << L"Technique not valid\n";

        //Get world view projection matrix variable
        m_pMatWorldViewProjVariable = m_pEffect->GetVariableByName("gWorldViewProj")->AsMatrix();
        if (!m_pMatWorldViewProjVariable->IsValid())
            std::wcout << L"m_pMatWorldViewProjVariable is not valid\n";

        //Create sampler states, can be used in any deriving class
        D3D11_SAMPLER_DESC samplerDesc = {};
        samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
        samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
        samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;

        // Point sampling
        samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        pDevice->CreateSamplerState(&samplerDesc, &m_pSamplerPoint);

        // Linear sampling
        samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        pDevice->CreateSamplerState(&samplerDesc, &m_pSamplerLineair);

        // Anisotropic sampling
        samplerDesc.Filter = D3D11_FILTER_ANISOTROPIC;
        pDevice->CreateSamplerState(&samplerDesc, &m_pSamplerAnisotropic);

        //Get SamplerState variable
        m_pDiffuseSamplerStateVariable = m_pEffect->GetVariableByName("gDiffuseSamplerState")->AsSampler();
        if (!m_pDiffuseSamplerStateVariable->IsValid())
            std::wcout << L"m_pDiffuseSamplerStateVariable is not valid\n";
	}

    EffectBase::~EffectBase()
    {
        m_pDiffuseSamplerStateVariable->Release();
        m_pSamplerPoint->Release();
        m_pSamplerLineair->Release();
        m_pSamplerAnisotropic->Release();

        m_pMatWorldViewProjVariable->Release();

        m_pTechnique->Release();
        m_pEffect->Release();
    }

    ID3DX11Effect* EffectBase::LoadEffect(ID3D11Device* pDevice, const std::wstring& assetPath)
    {
        HRESULT result;
        ID3D10Blob* pErrorBlob{ nullptr };
        ID3DX11Effect* pEffect;

        DWORD shaderFlags = 0;
#if defined(DEBUG) || defined(_DEBUG)
        shaderFlags |= D3DCOMPILE_DEBUG;
        shaderFlags |= D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

        result = D3DX11CompileEffectFromFile(assetPath.c_str(),
            nullptr,
            nullptr,
            shaderFlags,
            0,
            pDevice,
            &pEffect,
            &pErrorBlob
        );

        //if (FAILED(result))
        //    return pEffect;

        if (pErrorBlob)
        {
            const char* pErrors = static_cast<char*>(pErrorBlob->GetBufferPointer());
            std::wstringstream ss{};
            for (unsigned int i{}; i < pErrorBlob->GetBufferSize(); ++i)
                ss << pErrors[i];

            OutputDebugStringW(ss.str().c_str());
            pErrorBlob->Release();
            pErrorBlob = nullptr;

            std::wcout << ss.str() << std::endl;
        }
        else
        {
            std::wstringstream ss{};
            ss << "EffectLoader: Failed to CreateEffectFromFile!\nPath: " << assetPath;
            std::wcout << ss.str() << std::endl;
        }

        return pEffect;
    }

    ID3DX11EffectTechnique* EffectBase::GetTechnique() const
    {
        return m_pTechnique;
    }

    ID3DX11Effect* EffectBase::GetEffect() const
    {
        return m_pEffect;
    }
    void EffectBase::SetWorldViewProjVariable(const float* pData)
    {
        m_pMatWorldViewProjVariable->SetMatrix(pData);
    }
    void EffectBase::SetDiffuseSamplerStateVariable(SamplerState state)
    {
        if (!m_pDiffuseSamplerStateVariable || m_SamplerState == state)
            return;

        m_SamplerState = state;

        switch (state)
        {
        case SamplerState::Point:
            m_pDiffuseSamplerStateVariable->SetSampler(0, m_pSamplerPoint);
            break;
        case SamplerState::Linear:
            m_pDiffuseSamplerStateVariable->SetSampler(0, m_pSamplerLineair);
            break;
        case SamplerState::Anisotropic:
            m_pDiffuseSamplerStateVariable->SetSampler(0, m_pSamplerAnisotropic);
            break;
        }
    }
}
