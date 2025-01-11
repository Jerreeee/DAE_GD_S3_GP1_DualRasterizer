#include "DataTypes.h"

namespace dae
{
	std::vector<std::string> gShadingModeNames{ "ObservedArea", "Diffuse", "Specular", "Combined" };
	std::vector<std::string> gRasterizerMethodNames{ "CPU", "GPU" };
	std::vector<std::string> gCullModeNames{ "Back", "Front", "None" };
	std::vector<std::string> gSamplerStateNames{ "Point", "Linear", "Anisotropic" };

	ScreenProjVertex& ScreenProjTriangle::operator[](int idx)
	{
		idx %= 3;
		if (idx == 0) return v0;
		else if (idx == 1) return v1;
		else return v2;
	}

	const ScreenProjVertex& ScreenProjTriangle::operator[](int idx) const
	{
		idx %= 3;
		if (idx == 0) return v0;
		else if (idx == 1) return v1;
		else return v2;
	}

	//Checks if a point lies inside of a triangle in the flat XY plane (!!z component is not used!!)
	bool ScreenProjTriangle::HitTest(const Vector2& point2D, std::array<float, 3>& baryCoords, CullMode cullMode) const
	{
		float signedParallelogramArea = Vector2::Cross(GetEdge3D(0, 1), GetEdge3D(0, 2));
		bool isFrontFace = signedParallelogramArea > 0;
		float parallelogramArea = std::abs(signedParallelogramArea);
		//Loop over all the edges in the triangle and check if the point2D is on
		//the correct side of the infinite line defined by each edge
		int flip = cullMode == CullMode::Front ? -1 : 1;
		for (uint8_t i = 0; i < 3; ++i)
		{
			Vector2 vCurrent = (*this)[i].position.GetXY();
			Vector2 vNext = (*this)[(i + 1) % 3].position.GetXY();
			Vector2 edgeDir = vNext - vCurrent;
			Vector2 dirToPixel = point2D - vCurrent;
			float area = Vector2::Cross(edgeDir, dirToPixel); //2D cross product -> signed area
			if (std::abs(area) < FLT_EPSILON) //too small
				return false;
			if (cullMode == CullMode::None && (isFrontFace && area < 0 || !isFrontFace && area > 0))
				return false;
			else if (area * flip < 0) //cullMode back/front
				return false;
			baryCoords[(i + 2) % 3] = std::abs(area) / parallelogramArea;
		}
		return true;
	}

	Vector2 ScreenProjTriangle::GetEdge2D(int fromIdx, int toIdx) const
	{
		return ((*this)[toIdx % 3].position - (*this)[fromIdx % 3].position).GetXY();
	}
	Vector3 ScreenProjTriangle::GetEdge3D(int fromIdx, int toIdx) const
	{
		return (*this)[toIdx % 3].position - (*this)[fromIdx % 3].position;
	}
	Bounds2DInt ScreenProjTriangle::GetBounds2DInt(int clampXmin, int clampXMax, int clampYMin, int clampYMax) const
	{
		Bounds2DInt bounds{};
		//calculate bounding box
		bounds.xMin =		(int) std::floor(	std::min({ v0.position.x, v1.position.x, v2.position.x }));
		bounds.xMax = 1 +	(int) std::ceil(	std::max({ v0.position.x, v1.position.x, v2.position.x }));
		bounds.yMin =		(int) std::floor(	std::min({ v0.position.y, v1.position.y, v2.position.y }));
		bounds.yMax = 1 +	(int) std::ceil(	std::max({ v0.position.y, v1.position.y, v2.position.y }));
		//clamp bounds to min/max values
		bounds.xMin = std::max(clampXmin, std::min(bounds.xMin, clampXMax));
		bounds.xMax = std::max(clampXmin, std::min(bounds.xMax, clampXMax));
		bounds.yMin = std::max(clampYMin, std::min(bounds.yMin, clampYMax));
		bounds.yMax = std::max(clampYMin, std::min(bounds.yMax, clampYMax));
		return bounds;
	}
}