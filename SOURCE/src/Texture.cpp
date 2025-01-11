#include "pch.h"
#include "Texture.h"
#include "Vector2.h"
#include <SDL_image.h>
#include <cassert>

namespace dae
{
	Texture::Texture(ID3D11Device* pDevice, SDL_Surface* pSurface) :
		//CPU init
		m_pSurface{ pSurface },
		m_pSurfacePixels{ (uint32_t*)pSurface->pixels }
	{
		//GPU init
		DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM;
		D3D11_TEXTURE2D_DESC desc{};
		desc.Width = pSurface->w;
		desc.Height = pSurface->h;
		desc.MipLevels = 1;
		desc.ArraySize = 1;
		desc.Format = format;
		desc.SampleDesc.Count = 1;
		desc.SampleDesc.Quality = 0;
		desc.Usage = D3D11_USAGE_DEFAULT;
		desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		desc.CPUAccessFlags = 0;
		desc.MiscFlags = 0;

		D3D11_SUBRESOURCE_DATA initData;
		initData.pSysMem = pSurface->pixels;
		initData.SysMemPitch = static_cast<UINT>(pSurface->pitch);
		initData.SysMemSlicePitch = static_cast<UINT>(pSurface->h * pSurface->pitch);
		HRESULT result = pDevice->CreateTexture2D(&desc, &initData, &m_pResource);

		D3D11_SHADER_RESOURCE_VIEW_DESC SRVDesc{};
		SRVDesc.Format = format;
		SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		SRVDesc.Texture2D.MipLevels = 1;
		result = pDevice->CreateShaderResourceView(m_pResource, &SRVDesc, &m_pSRV);
	}

	Texture::~Texture()
	{
		SDL_FreeSurface(m_pSurface);

		m_pResource->Release();
		m_pSRV->Release();
	}

	Texture* Texture::LoadFromFile(ID3D11Device* pDevice, const std::string& path)
	{
		SDL_Surface* pSurface = IMG_Load(path.c_str());
		if (!pSurface)
			return nullptr;
		return new Texture(pDevice, pSurface);
	}

	ColorRGB Texture::Sample(const Vector2& uv) const
	{
		//Sample the correct texel for the given uv
		Vector2 uvClamped{};
		uvClamped.x = std::max(0.f, std::min(1.f, uv.x));
		uvClamped.y = std::max(0.f, std::min(1.f, uv.y));
		uint32_t x = uint32_t(std::roundf(uvClamped.x * m_pSurface->w));
		uint32_t y = uint32_t(std::roundf(uvClamped.y * m_pSurface->h));
		uint32_t pixel = m_pSurfacePixels[x + y * m_pSurface->w];
		uint8_t r{}, g{}, b{};
		SDL_GetRGB(pixel, m_pSurface->format, &r, &g, &b);
		return ColorRGB{ float(r) / 255, float(g) / 255, float(b) / 255 };
	}

	ID3D11ShaderResourceView* Texture::GetSRV() const
	{
		return m_pSRV;
	}
}