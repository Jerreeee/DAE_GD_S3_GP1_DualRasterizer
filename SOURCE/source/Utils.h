#pragma once
#include <fstream>
#include "Math.h"
#include "Mesh.h"

namespace dae
{
	namespace Utils
	{
		//Just parses m_Vertices and m_Indices
#pragma warning(push)
#pragma warning(disable : 4505) //Warning unreferenced local function
		static bool ParseOBJ(const std::string& filename, std::vector<VertexIn>& m_Vertices, std::vector<uint32_t>& m_Indices, bool flipAxisAndWinding = true)
		{
			std::ifstream file(filename);
			if (!file)
				return false;

			std::vector<Vector3> positions{};
			std::vector<Vector3> normals{};
			std::vector<Vector2> UVs{};

			m_Vertices.clear();
			m_Indices.clear();

			std::string sCommand;
			// start a while iteration ending when the end of file is reached (ios::eof)
			while (!file.eof())
			{
				//read the first word of the string, use the >> operator (istream::operator>>) 
				file >> sCommand;
				//use conditional statements to process the different commands	
				if (sCommand == "#")
				{
					// Ignore Comment
				}
				else if (sCommand == "v")
				{
					//Vertex
					float x, y, z;
					file >> x >> y >> z;

					positions.emplace_back(x, y, z);
				}
				else if (sCommand == "vt")
				{
					// Vertex TexCoord
					float u, v;
					file >> u >> v;
					UVs.emplace_back(u, 1 - v);
				}
				else if (sCommand == "vn")
				{
					// Vertex Normal
					float x, y, z;
					file >> x >> y >> z;

					normals.emplace_back(x, y, z);
				}
				else if (sCommand == "f")
				{
					//if a face is read:
					//construct the 3 m_Vertices, add them to the vertex array
					//add three m_Indices to the index array
					//add the material index as attibute to the attribute array
					//
					// Faces or triangles
					VertexIn vertex{};
					size_t iPosition, iTexCoord, iNormal;

					uint32_t tempIndices[3];
					for (size_t iFace = 0; iFace < 3; iFace++)
					{
						// OBJ format uses 1-based arrays
						file >> iPosition;
						vertex.position = positions[iPosition - 1];

						if ('/' == file.peek())//is next in buffer ==  '/' ?
						{
							file.ignore();//read and ignore one element ('/')

							if ('/' != file.peek())
							{
								// Optional texture coordinate
								file >> iTexCoord;
								vertex.uv = UVs[iTexCoord - 1];
							}

							if ('/' == file.peek())
							{
								file.ignore();

								// Optional vertex normal
								file >> iNormal;
								vertex.normal = normals[iNormal - 1];
							}
						}
						m_Vertices.push_back(vertex);
						tempIndices[iFace] = uint32_t(m_Vertices.size()) - 1;
						//m_Indices.push_back(uint32_t(m_Vertices.size()) - 1);
					}

					m_Indices.push_back(tempIndices[0]);
					if (flipAxisAndWinding) 
					{
						m_Indices.push_back(tempIndices[2]);
						m_Indices.push_back(tempIndices[1]);
					}
					else
					{
						m_Indices.push_back(tempIndices[1]);
						m_Indices.push_back(tempIndices[2]);
					}
				}
				//read till end of line and ignore all remaining chars
				file.ignore(1000, '\n');
			}

			//Cheap Tangent Calculations
			for (uint32_t i = 0; i < m_Indices.size(); i += 3)
			{
				uint32_t index0 = m_Indices[i];
				uint32_t index1 = m_Indices[size_t(i) + 1];
				uint32_t index2 = m_Indices[size_t(i) + 2];

				const Vector3& p0 = m_Vertices[index0].position;
				const Vector3& p1 = m_Vertices[index1].position;
				const Vector3& p2 = m_Vertices[index2].position;
				const Vector2& uv0 = m_Vertices[index0].uv;
				const Vector2& uv1 = m_Vertices[index1].uv;
				const Vector2& uv2 = m_Vertices[index2].uv;

				const Vector3 edge0 = p1 - p0;
				const Vector3 edge1 = p2 - p0;
				const Vector2 diffX = Vector2(uv1.x - uv0.x, uv2.x - uv0.x);
				const Vector2 diffY = Vector2(uv1.y - uv0.y, uv2.y - uv0.y);
				float r = 1.f / Vector2::Cross(diffX, diffY);

				Vector3 tangent = (edge0 * diffY.y - edge1 * diffY.x) * r;
				m_Vertices[index0].tangent += tangent;
				m_Vertices[index1].tangent += tangent;
				m_Vertices[index2].tangent += tangent;
			}

			//Create the Tangents (reject)
			for (auto& v : m_Vertices)
			{
				v.tangent = Vector3::Reject(v.tangent, v.normal).Normalized();

				if(flipAxisAndWinding)
				{
					v.position.z *= -1.f;
					v.normal.z *= -1.f;
					v.tangent.z *= -1.f;
				}
			}

			return true;
		}
#pragma warning(pop)
	}
}