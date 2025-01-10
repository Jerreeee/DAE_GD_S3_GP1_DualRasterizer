#pragma once
#include "EffectBase.h"
#include "Mesh.h"
#include <functional>

struct SDL_Window;
struct SDL_Surface;

namespace dae
{
	class Mesh;
	class Camera;

	class Renderer final
	{
	public:
		Renderer(SDL_Window* pWindow);
		~Renderer();

		Renderer(const Renderer&) = delete;
		Renderer(Renderer&&) noexcept = delete;
		Renderer& operator=(const Renderer&) = delete;
		Renderer& operator=(Renderer&&) noexcept = delete;

		void Update(const Timer* pTimer);
		void Render();

		void ToggleRenderMethod();

		void CycleSamplerState();
	private:
		//#####################
		// Member functions
		//#####################
		void SetRenderMethod();
		//CPU
		void RenderCPU();
		void CPUVertexTransformationFunction(std::unique_ptr<Mesh>& mesh) const;
		bool CPUOutsideFrustum(const ScreenProjTriangle& triangle) const;
		void CPUVertexNDCToScreenSpace(ScreenProjVertex& v) const;
		void CPURasterize(const ScreenProjTriangle& triangle, const Material& mat);
		void CPUPixelShader(const PixelData& p, const Material& mat);
		//GPU
		void RenderGPU() const;

		//#####################
		// Datamembers
		//#####################
		SDL_Window* m_pWindow{};
		int m_Width{};
		int m_Height{};

		std::unique_ptr<Camera> m_pCamera{};
		std::vector<std::unique_ptr<Mesh>> m_pMeshes{};

		//Render Methods
		enum class RenderMethod
		{
			RenderCPU, RenderGPU, Count
		};
		RenderMethod m_RenderMethod{ RenderMethod::RenderGPU };
		std::function<void()> m_RenderFunc{};
		std::function<void()> m_CPURasterizerFunc{};
		std::function<void()> m_DirectXRasterizerFunc{};

		//CPU Rasterizer
		SDL_Surface* m_pFrontBuffer{ nullptr };
		SDL_Surface* m_pBackBuffer{ nullptr };
		uint32_t* m_pBackBufferPixels{};
		float* m_pDepthBufferPixels{};

		//DirectX Rasterizer
		bool m_IsDirectXInitialized{ false };
		HRESULT InitializeDirectX();
		ID3D11Device* m_pDevice{};
		ID3D11DeviceContext* m_pDeviceContext{};
		IDXGISwapChain* m_pSwapChain{};
		ID3D11Texture2D* m_pDepthStencilBuffer{};
		ID3D11DepthStencilView* m_pDepthStencilView{};
		ID3D11Resource* m_pRenderTargetBuffer{};
		ID3D11RenderTargetView* m_pRenderTargetView{};
		EffectBase::SamplerState m_SamplerState{ EffectBase::SamplerState::Point };
	};
}
