#pragma once
#include "EffectBase.h"
#include "Mesh.h"
#include <functional>

struct SDL_Window;
struct SDL_Surface;

namespace dae
{
	class Mesh;
	struct Camera;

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

		//Shared
		void ToggleRenderMethod();			//F1
		void ToggleRotateMeshes();			//F2
		void CycleCullModes();				//F9
		void ToggleUseUniformClearColor(); //F10
		void IncreaseCameraSpeed(const Timer* pTimer); //LShift
		void ResetCamera();					//R
		//GPU
		void ToggleFireFXMesh();			//F3
		void CycleSamplerState();			//F4
		//CPU
		void CycleShadingMode();			//F5
		void ToggleNormalMap();				//F6
		void ToggleDepth();					//F7
		void ToggleShowBoundingBoxes();		//F8
		//CPU Debug
		void ToggleBreakOnDebugPixel();		//B
		void SetDebugPixel();				//P
	private:
		//#####################
		// Member functions
		//#####################
		void SetRenderMethod();
		float Remap(float value, float low1, float high1, float low2, float high2) const;
		void SetPixelColor(const ColorRGB& c, int px, int py);
		
		//CPU
		void RenderCPU();
		void CPUVertexTransformationFunction(std::unique_ptr<Mesh>& mesh) const;
		bool CPUOutsideFrustum(const ScreenProjTriangle& triangle) const;
		void CPUVertexNDCToScreenSpace(ScreenProjVertex& v) const;
		void CPURasterize(const ScreenProjTriangle& triangle, const Material& mat);
		void CPUDrawTriangleBoundingBox(const ScreenProjTriangle& triangle);
		void CPUPixelShader(const PixelData& p, const Material& mat);
		ColorRGB Lambert(float kd, const ColorRGB& cd) const;
		ColorRGB Phong(float ks, float exp, const ColorRGB& specularColor, const Vector3& l, const Vector3& v, const Vector3& n) const;
		
		//GPU
		void RenderGPU() const;

		//#####################
		// Datamembers
		//#####################
		SDL_Window* m_pWindow{};
		int m_Width{};
		int m_Height{};
		bool m_RotateMeshes{};
		bool m_UseUniformClearColor{};
		CullMode m_CullMode{ CullMode::Back };
		ColorRGB m_UniformClearColor{};
		bool m_BreakOnDebugPixel{};
		Vector2I m_DebugPixel{};

		std::unique_ptr<Camera> m_pCamera{};
		std::vector<std::unique_ptr<Mesh>> m_pMeshes{};

		//Render Methods
		RasterizerMethod m_RasterizerMethod{ RasterizerMethod::GPU };
		std::function<void()> m_RenderFunc{};
		std::function<void()> m_CPURasterizerFunc{};
		std::function<void()> m_DirectXRasterizerFunc{};

		//CPU Rasterizer
		bool m_ShowDepth{};
		bool m_ShowNormalMap{ true };
		bool m_ShowBoundingBoxes{};
		ColorRGB m_CPUClearColor{};
		SDL_Surface* m_pFrontBuffer{ nullptr };
		SDL_Surface* m_pBackBuffer{ nullptr };
		uint32_t* m_pBackBufferPixels{};
		float* m_pDepthBufferPixels{};
		ShadingMode m_ShadingMode{ ShadingMode::Combined };

		//DirectX Rasterizer
		bool m_IsDirectXInitialized{ false };
		float m_DirectXClearColor[4]{};
		HRESULT InitializeDirectX();
		ID3D11Device* m_pDevice{};
		ID3D11DeviceContext* m_pDeviceContext{};
		IDXGISwapChain* m_pSwapChain{};
		ID3D11Texture2D* m_pDepthStencilBuffer{};
		ID3D11DepthStencilView* m_pDepthStencilView{};
		ID3D11Resource* m_pRenderTargetBuffer{};
		ID3D11RenderTargetView* m_pRenderTargetView{};
		SamplerState m_SamplerState{ SamplerState::Point };
	};
}
