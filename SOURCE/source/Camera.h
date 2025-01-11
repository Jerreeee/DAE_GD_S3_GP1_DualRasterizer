#pragma once
#include <cassert>
#include <SDL_keyboard.h>
#include <SDL_mouse.h>
#include <iostream>
#include "Math.h"
#include "Timer.h"

namespace dae
{
	struct Camera
	{
		Camera() = default;

		Vector3 origin{};
		Vector3 initialOrigin{};
		float fovAngle{90.f};
		float fov{};
		float aspectRatio{};
		float nearPlane{};
		float farPlane{};

		Vector3 forward{Vector3::UnitZ};
		Vector3 up{Vector3::UnitY};
		Vector3 right{Vector3::UnitX};
		Vector2I debugPixel{};

		float totalPitch{};
		float totalYaw{};
		float localOffsetZ{};

		const float movementSpeed{ 30.0f };

		Matrix worldMatrix{};
		Matrix viewMatrix{};
		Matrix projectionMatrix{};

#pragma region Functions
		Matrix GetViewMatrix()
		{
			return viewMatrix;
		}

		Matrix GetProjectionMatrix()
		{
			return projectionMatrix;
		}

		Matrix GetViewProjectionMatrix()
		{
			return viewMatrix * projectionMatrix;
		}

		void Initialize(float _aspectRatio, float _fovAngle = 90.f, Vector3 _origin = { 0.f,0.f,0.f }, float _nearPlane = 1.f, float _farPlane = 100.f)
		{
			aspectRatio = _aspectRatio;
			fovAngle = _fovAngle;
			fov = tanf((fovAngle * TO_RADIANS) / 2.f);
			origin = _origin;
			initialOrigin = _origin;
			nearPlane = _nearPlane;
			farPlane = _farPlane;

			CalculateViewMatrix();
			//projectionMatrix should be updated when fov / aspectRatio changes
			CalculateProjectionMatrix();
		}

		void Reset()
		{
			origin = initialOrigin;
			localOffsetZ = 0;
			totalPitch = 0;
			totalYaw = 0;
			forward = { Vector3::UnitZ };
			up = { Vector3::UnitY };
			right = { Vector3::UnitX };
			CalculateViewMatrix();
		}

		void CalculateViewMatrix()
		{
			right = Vector3::Cross(Vector3::UnitY, forward).Normalized();
			up = Vector3::Cross(forward, right).Normalized(); 
			worldMatrix = Matrix{ right, up, forward, origin + localOffsetZ * forward };
			viewMatrix = worldMatrix.Inverse();
			//Same as: ViewMatrix => Matrix::CreateLookAtLH(...)
		}

		void CalculateProjectionMatrix()
		{
			projectionMatrix = Matrix::CreatePerspectiveFovLH(fov, aspectRatio, nearPlane, farPlane);
		}

		void Update(const Timer* pTimer)
		{
			const float deltaTime = pTimer->GetElapsed();

			//Keyboard Input
			const uint8_t* pKeyboardState = SDL_GetKeyboardState(nullptr);

			//Mouse Input
			int relMouseX{}, relMouseY{};
			int mouseX{}, mouseY{};

			const uint32_t relMouseState = SDL_GetRelativeMouseState(&relMouseX, &relMouseY);
			const uint32_t mouseState = SDL_GetMouseState(&mouseX, &mouseY);
			bool LMBPressed = relMouseState & SDL_BUTTON_LMASK;
			bool RMBPressed = relMouseState & SDL_BUTTON_RMASK;
			//Mouse controls
			if (LMBPressed || RMBPressed)
			{
				const float scale{ 0.01f };

				if (!LMBPressed && RMBPressed) //rotate pitch world
					totalPitch += -relMouseY * scale;
				if (LMBPressed != RMBPressed) //rotate yaw world
					totalYaw += relMouseX * scale;

				Matrix pitch = Matrix::CreateRotationX(totalPitch);
				Matrix yaw = Matrix::CreateRotationY(totalYaw);
				Matrix rot = pitch * yaw;
				forward = rot.TransformVector(Vector3::UnitZ);

				if (LMBPressed && RMBPressed) //World move up/down
					origin += movementSpeed * 10.f * -relMouseY * Vector3::UnitY * deltaTime;
				else if (LMBPressed) //local move forward/backward
					localOffsetZ += movementSpeed * 20.f * -relMouseY * deltaTime;
			}
			else //reset local offset
				localOffsetZ = 0;

			//Set debug pixel
			if (pKeyboardState[SDL_SCANCODE_P])
			{
				debugPixel = Vector2I{ mouseX, mouseY };
				std::cout << "Debug pixel changed to: {" << mouseX << ", " << mouseY << "}" << std::endl;
			}

			//Control movement using Arrows or WASD, Space and C
			if (pKeyboardState[SDL_SCANCODE_A] || pKeyboardState[SDL_SCANCODE_LEFT])
				origin += -movementSpeed * right * deltaTime;
			if (pKeyboardState[SDL_SCANCODE_D] || pKeyboardState[SDL_SCANCODE_RIGHT])
				origin += movementSpeed * right * deltaTime;
			if (pKeyboardState[SDL_SCANCODE_W] || pKeyboardState[SDL_SCANCODE_UP])
				origin += movementSpeed * forward * deltaTime;
			if (pKeyboardState[SDL_SCANCODE_S] || pKeyboardState[SDL_SCANCODE_DOWN])
				origin += -movementSpeed * forward * deltaTime;
			if (pKeyboardState[SDL_SCANCODE_C])
				origin += -movementSpeed * Vector3::UnitY * deltaTime;
			if (pKeyboardState[SDL_SCANCODE_SPACE])
				origin += movementSpeed * Vector3::UnitY * deltaTime;

			//Update Matrices
			CalculateViewMatrix();
		}
	};
#pragma endregion
}
