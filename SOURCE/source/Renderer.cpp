#include "pch.h"
#include "Renderer.h"
#include "Mesh.h"
#include "Camera.h"
#include "Utils.h"
#include "Texture.h"

namespace dae {

	Renderer::Renderer(SDL_Window* pWindow) :
		m_pWindow(pWindow),
		m_UniformClearColor{ 0.1f, 0.1f, 0.1f },
		m_CPUClearColor{ 0.39f, 0.39f, 0.39f },
		m_DirectXClearColor{ 0.39f, 0.59f, 0.93f, 1.f }
	{
		//Initialize
		SDL_GetWindowSize(pWindow, &m_Width, &m_Height);

		//Initialize CPU resources
		m_pFrontBuffer = SDL_GetWindowSurface(pWindow);
		m_pBackBuffer = SDL_CreateRGBSurface(0, m_Width, m_Height, 32, 0, 0, 0, 0);
		m_pBackBufferPixels = (uint32_t*)m_pBackBuffer->pixels;
		m_pDepthBufferPixels = new float[m_Width * m_Height];

		//Initialize DirectX pipeline
		const HRESULT result = InitializeDirectX();
		if (FAILED(result))
			assert("DirectX initialization failed");
		m_IsDirectXInitialized = true;
		std::cout << "DirectX is initialized and ready!\n";

		//Initialize the camera
		float aspectRatio = float(m_Width) / m_Height;
		m_pCamera = std::make_unique<Camera>();
		m_pCamera->Initialize(aspectRatio, 45.f, { 0, 0, 0 });

		//Create meshes
		//Create Triangle Mesh
		//std::vector<VertexIn> m_Vertices{
		//	{{ 0,  3, 2}, {1.f, 0.f, 0.f}, {0.5f, 1.0f}},
		//	{{ 3, -3, 2}, {0.f, 0.f, 1.f}, {1.0f, 0.0f}},
		//	{{-3, -3, 2}, {0.f, 1.f, 0.f}, {0.0f, 0.0f}},
		//};
		//std::vector<uint32_t> m_Indices{ 0,1,2 };

		//Create Quad mesh
		//Mesh::InitData quadMeshData{ Mesh::DirectXType::DiffuseMapOnly };
		//quadMeshData.m_Vertices = std::vector<VertexIn>{
		//	{{-3,  3, 2}, {1.f, 1.f, 1.f}, {0.0f, 0.0f}}, //0
		//	{{ 0,  3, 2}, {1.f, 1.f, 1.f}, {0.5f, 0.0f}}, //1
		//	{{ 3,  3, 2}, {1.f, 1.f, 1.f}, {1.0f, 0.0f}}, //2
		//	{{-3,  0, 2}, {1.f, 1.f, 1.f}, {0.0f, 0.5f}}, //3
		//	{{ 0,  0, 2}, {1.f, 1.f, 1.f}, {0.5f, 0.5f}}, //4
		//	{{ 3,  0, 2}, {1.f, 1.f, 1.f}, {1.0f, 0.5f}}, //5
		//	{{-3, -3, 2}, {1.f, 1.f, 1.f}, {0.0f, 1.0f}}, //6
		//	{{ 0, -3, 2}, {1.f, 1.f, 1.f}, {0.5f, 1.0f}}, //7
		//	{{ 3, -3, 2}, {1.f, 1.f, 1.f}, {1.0f, 1.0f}}, //8
		//};;
		//quadMeshData.m_Indices = std::vector<uint32_t>{
		//	3,0,4,
		//	0,1,4,
		//	4,1,5,
		//	1,2,5,
		//	6,3,7,
		//	3,4,7,
		//	7,4,8,
		//	4,5,8
		//};
		//quadMeshData.diffuseMapFilePath = "Resources/uv_grid_2.png";

		Matrix vehicleWorldMatrix{
			{1, 0, 0, 0},
			{0, 1, 0, 0},
			{0, 0, 1, 0},
			{0, 0, 50, 1},
		};
		vehicleWorldMatrix *= Matrix::CreateRotationY(0.f * PI / 180.f);

		Mesh::InitData vehicleMeshData{ Mesh::RasterizerMethod::Both };
		vehicleMeshData.worldMatrix = vehicleWorldMatrix;
		bool success = Utils::ParseOBJ("Resources/vehicle.obj", vehicleMeshData.vertices, vehicleMeshData.indices, true);
		vehicleMeshData.materialType = Material::Type::AllMaps;
		vehicleMeshData.diffuseMapFilePath = "Resources/vehicle_diffuse.png";
		vehicleMeshData.normalMapFilePath = "Resources/vehicle_normal.png";
		vehicleMeshData.specularMapFilePath = "Resources/vehicle_specular.png";
		vehicleMeshData.glossinessMapFilePath = "Resources/vehicle_gloss.png";

		Mesh::InitData fireMeshData{ Mesh::RasterizerMethod::DirectXRasterizer };
		fireMeshData.worldMatrix = vehicleWorldMatrix;
		success = Utils::ParseOBJ("Resources/fireFX.obj", fireMeshData.vertices, fireMeshData.indices);
		fireMeshData.materialType = Material::Type::DiffuseMapOnly;
		fireMeshData.diffuseMapFilePath = "Resources/fireFX_diffuse.png";

		m_pMeshes.emplace_back(std::make_unique<Mesh>(m_pDevice, std::move(vehicleMeshData)));
		m_pMeshes.emplace_back(std::make_unique<Mesh>(m_pDevice, std::move(fireMeshData)));

		m_CPURasterizerFunc = std::bind(&Renderer::RenderCPU, this);
		m_DirectXRasterizerFunc = std::bind(&Renderer::RenderGPU, this);
		SetRenderMethod();
	}

	Renderer::~Renderer()
	{
		//Free CPU Rasterizer resources
		delete[] m_pDepthBufferPixels;

		//Free DirectX Rasterizer resources
		if (m_pDeviceContext)
		{
			m_pDeviceContext->ClearState();
			m_pDeviceContext->Flush();
			m_pDeviceContext->Release();
		}
	}

	void Renderer::Update(const Timer* pTimer)
	{
		m_pCamera->Update(pTimer);

		if (m_RotateMeshes)
		{
			const float radPerSec{ PI / 4.f };
			for (std::unique_ptr<Mesh>& pMesh : m_pMeshes)
			{
				Matrix t = Matrix::CreateTranslation(pMesh->m_WorldMatrix.GetTranslation());
				Matrix tInv = Matrix::CreateTranslation(-pMesh->m_WorldMatrix.GetTranslation());
				pMesh->m_WorldMatrix *= tInv * Matrix::CreateRotationY(radPerSec * pTimer->GetElapsed()) * t;
			}
		}
	}

	void Renderer::Render()
	{
		m_RenderFunc();
	}

	void Renderer::SetRenderMethod()
	{
		switch (m_RasterizerMethod)
		{
		case RasterizerMethod::CPU:
			m_RenderFunc = m_CPURasterizerFunc;
			break;
		case RasterizerMethod::GPU:
			m_RenderFunc = m_DirectXRasterizerFunc;
			break;
		}
		std::cout << "Rasterizer method change to: " << gRasterizerMethodNames[int(m_RasterizerMethod)] << "\n";
	}

	float Renderer::Remap(float value, float low1, float high1, float low2, float high2) const
	{
		float percInLow = (value - low1) / (high1 - low1);
		percInLow = std::max(0.f, std::min(percInLow, 1.f));
		return low2 + percInLow * (high2 - low2);
	}

	void Renderer::SetPixelColor(const ColorRGB& c, int px, int py)
	{
		//Update Color in Buffer
		int pixelIdx = px + py * m_Width;
		m_pBackBufferPixels[pixelIdx] = SDL_MapRGB(m_pBackBuffer->format,
			static_cast<uint8_t>(c.r * 255),
			static_cast<uint8_t>(c.g * 255),
			static_cast<uint8_t>(c.b * 255));
	}

	void Renderer::RenderCPU()
	{
		//Lock BackBuffer
		SDL_LockSurface(m_pBackBuffer);

		//Reset backbuffer
		if (m_UseUniformClearColor)
			SDL_FillRect(m_pBackBuffer, nullptr, SDL_MapRGB(m_pBackBuffer->format,
				uint8_t(m_UniformClearColor.r * 255.f),
				uint8_t(m_UniformClearColor.g * 255.f),
				uint8_t(m_UniformClearColor.b * 255.f)));
		else
			SDL_FillRect(m_pBackBuffer, nullptr, SDL_MapRGB(m_pBackBuffer->format,
				uint8_t(m_CPUClearColor.r * 255.f),
				uint8_t(m_CPUClearColor.g * 255.f),
				uint8_t(m_CPUClearColor.b * 255.f)));
		//Reset depth buffer
		std::fill_n(m_pDepthBufferPixels, m_Width * m_Height, 1.f);

		for (std::unique_ptr<Mesh>& pMesh : m_pMeshes)
		{
			if (!pMesh->m_Visible || pMesh->m_RenderMethod == Mesh::RasterizerMethod::DirectXRasterizer)
				continue;

			//### PROJECTION STAGE ###
			CPUVertexTransformationFunction(pMesh);

			//Triangle loop
			//i + 2 instead of pMesh.m_Indices.size() - 2 because that could cause underflow
			//because size() returns a size_t which is unsigned 0 - 2 will underflow and become very large
			int idxStep = 3;
			for (size_t i{}; i + 2 < pMesh->m_Indices.size(); i += idxStep)
			{
				//check same m_Indices => degenerate triangle
				if (pMesh->m_Indices[i] == pMesh->m_Indices[i + 1] ||
					pMesh->m_Indices[i] == pMesh->m_Indices[i + 2] ||
					pMesh->m_Indices[i + 1] == pMesh->m_Indices[i + 2])
					continue;

				ScreenProjTriangle triangle{
					pMesh->m_ScreenProjVertices[pMesh->m_Indices[i]],
					pMesh->m_ScreenProjVertices[pMesh->m_Indices[i + 1]],
					pMesh->m_ScreenProjVertices[pMesh->m_Indices[i + 2]]
				};

				//### OPTIMIZATION STAGE ###
				//Frustum culling
				if (CPUOutsideFrustum(triangle))
					continue;

				//convert x and y from NDC -> Screen space for rasterization stage
				CPUVertexNDCToScreenSpace(triangle[0]);
				CPUVertexNDCToScreenSpace(triangle[1]);
				CPUVertexNDCToScreenSpace(triangle[2]);

				//### RASTERIZATION STAGE ###
				if (m_ShowBoundingBoxes)
					CPUDrawTriangleBoundingBox(triangle);
				else
					CPURasterize(triangle, pMesh->GetMaterial());
			}
		}

		//Update SDL Surface
		SDL_UnlockSurface(m_pBackBuffer);
		SDL_BlitSurface(m_pBackBuffer, 0, m_pFrontBuffer, 0);
		SDL_UpdateWindowSurface(m_pWindow);
	}

	void Renderer::CPUVertexTransformationFunction(std::unique_ptr<Mesh>& pMesh) const
	{
		//Calculate world view projection matrix
		Matrix worldViewProjMatrix = pMesh->m_WorldMatrix * m_pCamera->viewMatrix * m_pCamera->projectionMatrix;
		for (size_t i{}; i < pMesh->m_Vertices.size(); ++i)
		{
			const VertexIn& v = pMesh->m_Vertices[i];
			pMesh->m_ScreenProjVertices[i].position = worldViewProjMatrix.TransformPoint(v.position.x, v.position.y, v.position.z, v.position.z);
			pMesh->m_ScreenProjVertices[i].position.x /= pMesh->m_ScreenProjVertices[i].position.w;
			pMesh->m_ScreenProjVertices[i].position.y /= pMesh->m_ScreenProjVertices[i].position.w;
			pMesh->m_ScreenProjVertices[i].position.z /= pMesh->m_ScreenProjVertices[i].position.w;
			//pMesh.m_ScreenProjVertices[i].position.w = 1 / pMesh.m_ScreenProjVertices[i].position.w; Some rasterizers store 1 / w

			//copy other attributes
			pMesh->m_ScreenProjVertices[i].color = ColorRGB(v.color);
			pMesh->m_ScreenProjVertices[i].uv = v.uv;
			pMesh->m_ScreenProjVertices[i].normal = pMesh->m_WorldMatrix.TransformVector(v.normal);
			pMesh->m_ScreenProjVertices[i].tangent = pMesh->m_WorldMatrix.TransformVector(v.tangent);

			//Calculate view direction
			pMesh->m_ScreenProjVertices[i].viewDirection = (m_pCamera->origin - pMesh->m_WorldMatrix.TransformPoint(v.position)).Normalized();
		}
	}

	bool Renderer::CPUOutsideFrustum(const ScreenProjTriangle& triangle) const
	{
		//depth culling: check if triangle z component is FULLY outside the frustum
		if (std::min({ triangle[0].position.z, triangle[1].position.z, triangle[2].position.z }) < 0 ||
			std::max({ triangle[0].position.z, triangle[1].position.z, triangle[2].position.z }) > 1)
			return true;
		//x frustum culling
		if (std::min({ triangle[0].position.x, triangle[1].position.x, triangle[2].position.z }) < -1 ||
			std::max({ triangle[0].position.x, triangle[1].position.x, triangle[2].position.z }) > 1)
			return true;
		//y frustum culling
		if (std::min({ triangle[0].position.y, triangle[1].position.y, triangle[2].position.y }) < -1 ||
			std::max({ triangle[0].position.y, triangle[1].position.y, triangle[2].position.y }) > 1)
			return true;
		return false;
	}

	void Renderer::CPUVertexNDCToScreenSpace(ScreenProjVertex& v) const
	{
		v.position.x = ((v.position.x + 1) / 2.f) * m_Width;
		v.position.y = ((1 - v.position.y) / 2.f) * m_Height;
	}

	void Renderer::CPURasterize(const ScreenProjTriangle& triangle, const Material& mat)
	{
		Bounds2DInt bounds = triangle.GetBounds2DInt(0, m_Width, 0, m_Height);
		for (int px{ bounds.xMin }; px < bounds.xMax; ++px)
		{
			for (int py{ bounds.yMin }; py < bounds.yMax; ++py)
			{
				if (m_BreakOnDebugPixel && px == m_DebugPixel.x && py == m_DebugPixel.y)
					int i = 0; //set breakpoint on this line

				int pixelIdx = px + py * m_Width;
				Vector2 pixel = { px + 0.5f, py + 0.5f };

				std::array<float, 3> baryCoords{};
				bool inside = triangle.HitTest(pixel, baryCoords, m_CullMode);
				if (!inside)
					continue;

				float zInterpolated = 1 / (
					(1 / triangle[0].position.z) * baryCoords[0] +
					(1 / triangle[1].position.z) * baryCoords[1] +
					(1 / triangle[2].position.z) * baryCoords[2]);

				//depth test
				bool succeededDepthTest = zInterpolated > 0 && zInterpolated < 1 && zInterpolated < m_pDepthBufferPixels[pixelIdx];
				if (!succeededDepthTest)
					continue;

				//update depth buffer
				m_pDepthBufferPixels[pixelIdx] = zInterpolated;

				float wInterpolated = 1 / (
					(1 / triangle[0].position.w) * baryCoords[0] +
					(1 / triangle[1].position.w) * baryCoords[1] +
					(1 / triangle[2].position.w) * baryCoords[2]);

				ScreenProjVertex pixelData{};
				pixelData.position = { (float)px, (float)py, zInterpolated, wInterpolated };
				pixelData.color = triangle.InterpolateAttrib(&ScreenProjVertex::color, baryCoords, wInterpolated);
				pixelData.uv = triangle.InterpolateAttrib(&ScreenProjVertex::uv, baryCoords, wInterpolated);
				pixelData.normal = triangle.InterpolateAttrib(&ScreenProjVertex::normal, baryCoords, wInterpolated);
				pixelData.normal.Normalize();
				pixelData.tangent = triangle.InterpolateAttrib(&ScreenProjVertex::tangent, baryCoords, wInterpolated);
				pixelData.tangent.Normalize();
				pixelData.viewDirection = triangle.InterpolateAttrib(&ScreenProjVertex::viewDirection, baryCoords, wInterpolated);;
				pixelData.viewDirection.Normalize();

				CPUPixelShader(pixelData, mat);
			}
		}
	}

	void Renderer::CPUDrawTriangleBoundingBox(const ScreenProjTriangle& triangle)
	{
		Bounds2DInt bounds = triangle.GetBounds2DInt(0, m_Width, 0, m_Height);
		for (int px{ bounds.xMin }; px < bounds.xMax; ++px)
			for (int py{ bounds.yMin }; py < bounds.yMax; ++py)
				SetPixelColor(colors::White, px, py);
	}

	void Renderer::CPUPixelShader(const PixelData& p, const Material& mat)
	{
		ColorRGB finalColor{ 1.f, 1.f, 1.f };
		const Vector3 lightDirection = { 0.577f, -0.577f, 0.577f };
		const float lightIntensity = 7.f;
		const float shininess = 25.f;
		const ColorRGB ambientColor = { 0.03f, 0.03f, 0.03f };

		if (m_ShowDepth)
		{
			float depthColor = Remap(p.position.z, 0.985f, 1.f, 0.f, 1.f); //0.9998f
			finalColor = { depthColor, depthColor, depthColor };
		}
		else
		{
			Vector3 normal = p.normal;
			if (m_ShowNormalMap)
			{
				Vector3 biNormal = Vector3::Cross(normal, p.tangent);
				Matrix tangentSpaceAxis = Matrix{ p.tangent, biNormal, normal, Vector3::Zero };
				normal = mat.pNormalMap->Sample(p.uv); //x,y: 0->1 z: 0.5->1
				normal = (2.f * normal) - 1.f; //x,y: -1->1 z: 0->1
				normal = tangentSpaceAxis.TransformVector(normal);
			}

			float observedArea = 1.f;
			if (m_ShadingMode == ShadingMode::ObservedArea || m_ShadingMode == ShadingMode::Combined)
				observedArea = std::max(0.f, Vector3::Dot(-lightDirection, normal));

			float kd = 0.7f;
			ColorRGB pixelColor = mat.pDiffuseMap->Sample(p.uv);
			ColorRGB diffuse{};
			if (m_ShadingMode == ShadingMode::Diffuse || m_ShadingMode == ShadingMode::Combined)
				diffuse = Lambert(kd, pixelColor);

			float ks = 1 - 0.7f;
			ColorRGB specularColor = mat.pSpecularMap->Sample(p.uv);
			float glossiness = shininess * mat.pGlossinessMap->Sample(p.uv).r;
			ColorRGB specular{};
			if (m_ShadingMode == ShadingMode::Specular || m_ShadingMode == ShadingMode::Combined)
				specular = Phong(ks, glossiness, specularColor, lightDirection, p.viewDirection, normal);

			ColorRGB BRDF{ colors::White };
			if (m_ShadingMode != ShadingMode::ObservedArea)
				BRDF = diffuse + specular + ambientColor;

			finalColor = lightIntensity * BRDF * observedArea;
		}

		//Update Color in Buffer
		finalColor.MaxToOne();
		SetPixelColor(finalColor, int(p.position.x), int(p.position.y));
	}

	/**
	 * \param kd Diffuse Reflection Coefficient
	 * \param cd Diffuse Color
	 * \return Lambert Diffuse Color
	 */
	ColorRGB Renderer::Lambert(float kd, const ColorRGB& cd) const
	{
		return (kd * cd) / PI; //divide by PI for equal distribution over the hemisphere
	}

	/**
	 * \param ks Specular Reflection Coefficient
	 * \param exp Phong Exponent
	 * \param specularColor
	 * \param l Incoming (incident) Light Direction
	 * \param v View Direction
	 * \param n Normal of the Surface
	 * \return Phong Specular Color
	 */
	ColorRGB Renderer::Phong(float ks, float exp, const ColorRGB& specularColor, const Vector3& l, const Vector3& v, const Vector3& n) const
	{
		Vector3 reflection = l - 2 * Vector3::Dot(n, l) * n;
		//reflection of the incoming light ray around the normal could point away from the view direction
		//clamp to 0 to avoid negative values and weird results
		float dot = std::max(0.f, Vector3::Dot(reflection, v));
		return specularColor * ks * std::powf(dot, exp);
	}

	void Renderer::RenderGPU() const
	{
		if (!m_IsDirectXInitialized)
			return;

		//1. Clear RTV & DSV
		if (m_UseUniformClearColor)
		{
			float color[4]{ m_UniformClearColor.r, m_UniformClearColor.g, m_UniformClearColor.b, 1.f };
			m_pDeviceContext->ClearRenderTargetView(m_pRenderTargetView, color);
		}
		else
			m_pDeviceContext->ClearRenderTargetView(m_pRenderTargetView, m_DirectXClearColor);
		m_pDeviceContext->ClearDepthStencilView(m_pDepthStencilView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.f, 0);
	
		//2. Set PIPELINE + INVOKE DRAW CALLS (=RENDER)
		for (const std::unique_ptr<Mesh>& pMesh : m_pMeshes)
			pMesh->RenderGPU(m_pDeviceContext, m_pCamera->GetViewProjectionMatrix(), m_pCamera->origin, m_SamplerState, m_CullMode);

		//3. Present Backbuffer (SWAP)
		m_pSwapChain->Present(0, 0);
	}

	void Renderer::ToggleRenderMethod()
	{
		int idx = int(m_RasterizerMethod);
		++idx %= int(RasterizerMethod::Count);
		m_RasterizerMethod = RasterizerMethod(idx);
		SetRenderMethod();
	}

	void Renderer::ToggleShowBoundingBoxes()
	{
		if (m_RasterizerMethod != RasterizerMethod::CPU)
			return;
		m_ShowBoundingBoxes = !m_ShowBoundingBoxes;
		m_ShowDepth = false;
	}

	void Renderer::ToggleBreakOnDebugPixel()
	{
		if (m_RasterizerMethod != RasterizerMethod::CPU)
			return;
		m_BreakOnDebugPixel = !m_BreakOnDebugPixel;
		std::cout << "BreakOnDebugPixel changed to: " << std::boolalpha << m_BreakOnDebugPixel << "\n";
	}

	void Renderer::SetDebugPixel()
	{
		if (m_RasterizerMethod != RasterizerMethod::CPU)
			return;
		SDL_GetMouseState(&m_DebugPixel.x, &m_DebugPixel.y);
		std::cout << "DebugPixel changed to: {" << m_DebugPixel.x << ", " << m_DebugPixel.y << "}\n";
	}

	void Renderer::ToggleRotateMeshes()
	{
		m_RotateMeshes = !m_RotateMeshes;
	}

	void Renderer::CycleCullModes()
	{
		int idx = int(m_CullMode);
		++idx %= int(CullMode::Count);
		m_CullMode = CullMode(idx);
		std::cout << "CullMode changed to: " << gCullModeNames[idx] << "\n";
	}

	void Renderer::ToggleUseUniformClearColor()
	{
		m_UseUniformClearColor = !m_UseUniformClearColor;
	}

	void Renderer::IncreaseCameraSpeed(const Timer* pTimer)
	{
		m_pCamera->movementSpeed += 10.f * pTimer->GetElapsed();
	}

	void Renderer::ResetCamera()
	{
		m_pCamera->Reset();
	}

	void Renderer::ToggleFireFXMesh()
	{
		if (m_RasterizerMethod != RasterizerMethod::GPU)
			return;
		m_pMeshes[1]->m_Visible = !m_pMeshes[1]->m_Visible;
	}

	HRESULT Renderer::InitializeDirectX()
	{
		//1. Create Device and DeviceContext
		D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_1;
		uint32_t createDeviceFlags = 0;
#if defined(DEBUG) || defined(_DEBUG)
		createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

		HRESULT result = D3D11CreateDevice(
			nullptr,
			D3D_DRIVER_TYPE_HARDWARE,
			0,
			createDeviceFlags,
			&featureLevel,
			1,
			D3D11_SDK_VERSION,
			&m_pDevice,
			nullptr,
			&m_pDeviceContext
		);

		if (FAILED(result))
			return result;

		//Create DXGI Factory
		IDXGIFactory1* pDxgiFactory{}; //release?
		result = CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&pDxgiFactory));
		if (FAILED(result))
			return result;

		//2. Create SwapChain
		DXGI_SWAP_CHAIN_DESC swapChainDesc{};
		swapChainDesc.BufferDesc.Width = m_Width;
		swapChainDesc.BufferDesc.Height = m_Height;
		swapChainDesc.BufferDesc.RefreshRate.Numerator = 1;
		swapChainDesc.BufferDesc.RefreshRate.Denominator = 60;
		swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		swapChainDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
		swapChainDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
		swapChainDesc.SampleDesc.Count = 1;
		swapChainDesc.SampleDesc.Quality = 0;
		swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swapChainDesc.BufferCount = 1;
		swapChainDesc.Windowed = true;
		swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
		swapChainDesc.Flags = 0;

		//Get the window handle HWND from the SDL backbuffer
		SDL_SysWMinfo sysWMInfo{};
		SDL_GetVersion(&sysWMInfo.version);
		SDL_GetWindowWMInfo(m_pWindow, &sysWMInfo);
		swapChainDesc.OutputWindow = sysWMInfo.info.win.window;

		//Create swapChain
		result = pDxgiFactory->CreateSwapChain(m_pDevice, &swapChainDesc, &m_pSwapChain);
		if (FAILED(result))
			return result;

		pDxgiFactory->Release();

		//3. Create DepthStencil (DS) & DepthStencilView (DSV)
		D3D11_TEXTURE2D_DESC depthStencilDesc{};
		depthStencilDesc.Width = m_Width;
		depthStencilDesc.Height = m_Height;
		depthStencilDesc.MipLevels = 1;
		depthStencilDesc.ArraySize = 1;
		depthStencilDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		depthStencilDesc.SampleDesc.Count = 1;
		depthStencilDesc.SampleDesc.Quality = 0;
		depthStencilDesc.Usage = D3D11_USAGE_DEFAULT;
		depthStencilDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
		depthStencilDesc.CPUAccessFlags = 0;
		depthStencilDesc.MiscFlags = 0;

		//DepthStencilView
		D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc{};
		depthStencilViewDesc.Format = depthStencilDesc.Format;
		depthStencilViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
		depthStencilViewDesc.Texture2D.MipSlice = 0;

		result = m_pDevice->CreateTexture2D(&depthStencilDesc, nullptr, &m_pDepthStencilBuffer);
		if (FAILED(result))
			return result;

		result = m_pDevice->CreateDepthStencilView(m_pDepthStencilBuffer, &depthStencilViewDesc, &m_pDepthStencilView);
		if (FAILED(result))
			return result;

		//4. Create RenderTarget (RT) & RenderTargetView (RTV)
		//Resource
		result = m_pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&m_pRenderTargetBuffer));
		if (FAILED(result))
			return result;

		//View
		result = m_pDevice->CreateRenderTargetView(m_pRenderTargetBuffer, nullptr, &m_pRenderTargetView);
		if (FAILED(result))
			return result;

		//5. Bind RTV & DSV to Output Merger Stage
		m_pDeviceContext->OMSetRenderTargets(1, &m_pRenderTargetView, m_pDepthStencilView);

		// Set Viewport
		D3D11_VIEWPORT viewport{};
		viewport.Width = static_cast<float>(m_Width);
		viewport.Height = static_cast<float>(m_Height);
		viewport.TopLeftX = 0.f;
		viewport.TopLeftY = 0.f;
		viewport.MinDepth = 0.f;
		viewport.MaxDepth = 1.f;
		m_pDeviceContext->RSSetViewports(1, &viewport);
		
		return result;
	}

	void Renderer::CycleSamplerState()
	{
		if (m_RasterizerMethod != RasterizerMethod::GPU)
			return;
		int idx = int(m_SamplerState);
		++idx %= int(SamplerState::Count);
		m_SamplerState = SamplerState(idx);
		std::cout << "SamplerState changed to: " << gSamplerStateNames[idx] << "\n";
	}

	void Renderer::CycleShadingMode()
	{
		if (m_RasterizerMethod != RasterizerMethod::CPU || m_ShowDepth)
			return;
		int idx = int(m_ShadingMode);
		++idx %= int(ShadingMode::Count);
		m_ShadingMode = ShadingMode(idx);
		std::cout << "ShadingMode changed to: " << gShadingModeNames[idx] << "\n";
	}

	void Renderer::ToggleNormalMap()
	{
		if (m_RasterizerMethod != RasterizerMethod::CPU || m_ShowDepth || m_ShowBoundingBoxes)
			return;
		m_ShowNormalMap = !m_ShowNormalMap;
	}

	void Renderer::ToggleDepth()
	{
		if (m_RasterizerMethod != RasterizerMethod::CPU)
			return;
		m_ShowDepth = !m_ShowDepth;
		m_ShowBoundingBoxes = false;
	}
}
