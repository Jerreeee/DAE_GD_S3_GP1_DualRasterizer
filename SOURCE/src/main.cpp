#include "pch.h"

#if defined(_DEBUG)
#include "vld.h"
#endif

#undef main
#include "Renderer.h"

using namespace dae;

void ShutDown(SDL_Window* pWindow)
{
	SDL_DestroyWindow(pWindow);
	SDL_Quit();
}

int main(int argc, char* args[])
{
	//Unreferenced parameters
	(void)argc;
	(void)args;

	//Create window + surfaces
	SDL_Init(SDL_INIT_VIDEO);

	const uint32_t width = 640;
	const uint32_t height = 480;

	SDL_Window* pWindow = SDL_CreateWindow(
		"GP1 DualRasterizer - Denayer Jeroen 2DAE10",
		SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED,
		width, height, 0);

	if (!pWindow)
		return 1;

	const Uint8* pKeyState = SDL_GetKeyboardState(NULL);

	//Initialize "framework"
	const auto pTimer = new Timer();
	const auto pRenderer = new Renderer(pWindow);
	bool printFPS{ true };

	//Start loop
	pTimer->Start();
	float printTimer = 0.f;
	bool isLooping = true;
	while (isLooping)
	{
		//--------- Get input events ---------
		SDL_Event e;
		while (SDL_PollEvent(&e))
		{
			switch (e.type)
			{
			case SDL_QUIT:
				isLooping = false;
				break;
			case SDL_KEYDOWN:
				if (e.key.repeat)
					break;

				if (e.key.keysym.scancode == SDL_SCANCODE_F1)
					pRenderer->ToggleRenderMethod();
				else if (e.key.keysym.scancode == SDL_SCANCODE_F2)
					pRenderer->ToggleRotateMeshes();
				else if (e.key.keysym.scancode == SDL_SCANCODE_F3)
					pRenderer->ToggleFireFXMesh();
				else if (e.key.keysym.scancode == SDL_SCANCODE_F4)
					pRenderer->CycleSamplerState();
				else if (e.key.keysym.scancode == SDL_SCANCODE_F5)
					pRenderer->CycleShadingMode();
				else if (e.key.keysym.scancode == SDL_SCANCODE_F6)
					pRenderer->ToggleNormalMap();
				else if (e.key.keysym.scancode == SDL_SCANCODE_F7)
					pRenderer->ToggleDepth();
				else if (e.key.keysym.scancode == SDL_SCANCODE_F8)
					pRenderer->ToggleShowBoundingBoxes();
				else if (e.key.keysym.scancode == SDL_SCANCODE_F9)
					pRenderer->CycleCullModes();
				else if (e.key.keysym.scancode == SDL_SCANCODE_F10)
					pRenderer->ToggleUseUniformClearColor();
				else if (e.key.keysym.scancode == SDL_SCANCODE_F11)
					printFPS = !printFPS;
				else if (e.key.keysym.scancode == SDL_SCANCODE_P && !e.key.repeat)
					pRenderer->SetDebugPixel();
				else if (e.key.keysym.scancode == SDL_SCANCODE_B && !e.key.repeat)
					pRenderer->ToggleBreakOnDebugPixel();
				else if (e.key.keysym.scancode == SDL_SCANCODE_R && !e.key.repeat)
					pRenderer->ResetCamera();
				break;
			default: ;
			}
		}
		//Check key states
		if (pKeyState[SDL_SCANCODE_LSHIFT])
		{
			pRenderer->IncreaseCameraSpeed(pTimer);
		}


		//--------- Update ---------
		pRenderer->Update(pTimer);

		//--------- GPU ---------
		pRenderer->Render();

		//--------- Timer ---------
		pTimer->Update();
		printTimer += pTimer->GetElapsed();
		if (printFPS && printTimer >= 1.f)
		{
			printTimer = 0.f;
			std::cout << "dFPS: " << pTimer->GetdFPS() << std::endl;
		}
	}
	pTimer->Stop();

	//Shutdown "framework"
	delete pRenderer;
	delete pTimer;

	ShutDown(pWindow);

	return 0;
}