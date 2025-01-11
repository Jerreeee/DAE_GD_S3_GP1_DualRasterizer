#pragma once
#include "Maths.h"
#include "vector"
#include <array>
#include <cstddef>
#include <memory>
#include <string>

namespace dae
{
	class Texture;

	struct Vector2I
	{
		int x;
		int y;
	};

	extern std::vector<std::string> gShadingModeNames;
	enum class ShadingMode
	{
		ObservedArea, Diffuse, Specular, Combined, Count
	};

	extern std::vector<std::string> gRasterizerMethodNames;
	enum class RasterizerMethod
	{
		CPU, GPU, Count
	};

	extern std::vector<std::string> gCullModeNames;
	enum class CullMode
	{
		Back, Front, None, Count
	};

	extern std::vector<std::string> gSamplerStateNames;
	enum class SamplerState
	{
		Point, Linear, Anisotropic, Count
	};

	struct VertexIn
	{
		Vector3 position;
		Vector3 color;
		Vector2 uv;
		Vector3 normal;
		Vector3 tangent;
	};

	struct Vertex
	{
		Vector3 position{};
		ColorRGB color{ colors::White };
		Vector2 uv{}; //W2
		Vector3 normal{}; //W4
		Vector3 tangent{}; //W4
		Vector3 viewDirection{}; //W4
	};

	struct ScreenProjVertex
	{
		Vector4 position{};
		ColorRGB color{ colors::White };
		Vector2 uv{};
		Vector3 normal{};
		Vector3 tangent{};
		Vector3 viewDirection{};
	};
	using PixelData = ScreenProjVertex;

	struct Bounds2DInt
	{
		int xMin, xMax;
		int yMin, yMax;
	};

	struct ScreenProjTriangle
	{
		ScreenProjVertex v0;
		ScreenProjVertex v1;
		ScreenProjVertex v2;

		ScreenProjVertex& operator[](int idx);
		const ScreenProjVertex& operator[](int idx) const;
		bool HitTest(const Vector2& point2D, std::array<float, 3>& baryCoords, CullMode cullMode) const;
		Vector2 GetEdge2D(int fromIdx, int toIdx) const;
		Vector3 GetEdge3D(int fromIdx, int toIdx) const;
		Bounds2DInt GetBounds2DInt(int clampXmin, int clampXMax, int clampYMin, int clampYMax) const;
		//template <typename MemberType>
		//size_t GetOffsetTo(MemberType ScreenProjVertex::* memberPtr)
		//{
		//	return reinterpret_cast<size_t>(&((ScreenProjVertex*)nullptr)->*memberPtr);
		//}
		template<typename MemberType>
		MemberType InterpolateAttrib(MemberType ScreenProjVertex::* memberPtr, std::array<float, 3> weights, float multiplier) const
		{
			MemberType result = ((v0.*memberPtr) / v0.position.w) * weights[0] +
				((v1.*memberPtr) / v1.position.w) * weights[1] +
				((v2.*memberPtr) / v2.position.w) * weights[2];
			return result * multiplier;
		}
	};

	enum class PrimitiveTopology
	{
		TriangleList,
		TriangleStrip
	};

	struct Material
	{
		/*
		DiffuseMapOnly: uses only the diffuse map
		AllMaps: uses all Maps
		*/
		enum class Type
		{
			DiffuseMapOnly, AllMaps
		};
		Type type;
		Texture* pDiffuseMap;
		Texture* pNormalMap;
		Texture* pSpecularMap;
		Texture* pGlossinessMap;
	};
}
