#include "pch.h"
#include "EffectAdvanced.h"
#include "Texture.h"

namespace dae
{
    EffectAdvanced::EffectAdvanced(ID3D11Device* pDevice, const std::wstring& assetPath) :
        EffectBase(pDevice, assetPath)
    {
        //Get matrices
        m_pMatWorldVariable = m_pEffect->GetVariableByName("gWorldMatrix")->AsMatrix();
        if (!m_pMatWorldVariable->IsValid())
            std::wcout << L"m_pMatWorldVariable is not valid\n";

        m_pCameraPosVariable = m_pEffect->GetVariableByName("gCameraPos")->AsVector();
        if (!m_pCameraPosVariable->IsValid())
            std::wcout << L"m_pCameraPosVariable is not valid\n";

        //Get Texture2D's
        m_pDiffuseMapVariable = m_pEffect->GetVariableByName("gDiffuseMap")->AsShaderResource();
        if (!m_pDiffuseMapVariable->IsValid())
            std::wcout << L"m_pMatWorldViewProjVariable is not valid\n";

        m_pNormalMapVariable = m_pEffect->GetVariableByName("gNormalMap")->AsShaderResource();
        if (!m_pNormalMapVariable->IsValid())
            std::wcout << L"m_pNormalMapVariable is not valid\n";

        m_pSpecularMapVariable = m_pEffect->GetVariableByName("gSpecularMap")->AsShaderResource();
        if (!m_pSpecularMapVariable->IsValid())
            std::wcout << L"m_pSpecularMapVariable is not valid\n";

        m_pGlossinessMapVariable = m_pEffect->GetVariableByName("gGlossinessMap")->AsShaderResource();
        if (!m_pGlossinessMapVariable->IsValid())
            std::wcout << L"m_pGlossinessMapVariable is not valid\n";
    }

    EffectAdvanced::~EffectAdvanced()
    {
        m_pMatWorldVariable->Release();
        m_pCameraPosVariable->Release();

        m_pDiffuseMapVariable->Release();
        m_pNormalMapVariable->Release();
        m_pSpecularMapVariable->Release();
        m_pGlossinessMapVariable->Release();
    }

    void EffectAdvanced::SetWorldVariable(const float* pData)
    {
        m_pMatWorldVariable->SetMatrix(pData);
    }
    void EffectAdvanced::SetCameraPosVariable(const float* pData)
    {
        m_pCameraPosVariable->SetFloatVector(pData);
    }
    void EffectAdvanced::SetDiffuseMap(Texture* pTexture)
    {
        m_pDiffuseMapVariable->SetResource(pTexture->GetSRV());
    }
    void EffectAdvanced::SetNormalMap(Texture* pTexture)
    {
        m_pNormalMapVariable->SetResource(pTexture->GetSRV());
    }
    void EffectAdvanced::SetSpecularMap(Texture* pTexture)
    {
        m_pSpecularMapVariable->SetResource(pTexture->GetSRV());
    }
    void EffectAdvanced::SetGlossinessMap(Texture* pTexture)
    {
        m_pGlossinessMapVariable->SetResource(pTexture->GetSRV());
    }
}
