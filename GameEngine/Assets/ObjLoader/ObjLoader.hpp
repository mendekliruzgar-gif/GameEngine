#pragma once

#include <glm/glm.hpp>
#include <glad/glad.h>

#include <string>
#include <vector>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <utility>

#define TINYOBJLOADER_IMPLEMENTATION
#define FASTFLOAT_CONSTEXPR20
#include "tiny_obj_loader.h"

struct Vertex 
{
	glm::vec3 position;
	glm::vec3 normal;
	glm::vec2 texCoord;
};

struct Mesh 
{
	unsigned int VAO = 0;
	unsigned int VBO = 0;
	unsigned int EBO = 0;
	unsigned int indexCount = 0;
	bool isLoaded = false;

	void destroy() 
	{
		if (VAO != 0) 
		{
			glDeleteVertexArrays(1, &VAO);
		}

		if (VBO != 0) 
		{
			glDeleteBuffers(1, &VBO);
		}

		if (EBO != 0) 
		{
			glDeleteBuffers(1, &EBO);
		}

		VAO = VBO = EBO = 0;
		indexCount = 0;
		isLoaded = false;
	}
};

class ObjLoader 
{
public:
	enum class LoaderMode 
	{
		Standard = 0,
		Alternative = 1
	};

	static LoaderMode currentLoaderMode;

	static Mesh& LoadModel(
		const std::string& path) 
	{
		std::string cacheKey = path + (currentLoaderMode == LoaderMode::Alternative 
											? "#alt" 
											: "#std");

		auto cached = meshCache.find(cacheKey);
		if (cached != meshCache.end()) 
		{
			return cached->second;
		}

		std::cout << "[ObjLoader] Loading model: "
				  << path
			      << " ("
				  << (currentLoaderMode == LoaderMode::Alternative 
						? "Alternative" 
						: "Standard")
				  << " mode)"
				  << std::endl;

		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		bool ok = (currentLoaderMode == LoaderMode::Alternative
						? LoadAlternativeObj(path, vertices, indices)
						: LoadTinyObj(path, vertices, indices));

		if (!ok 
		 || vertices.empty()
		 || indices.empty()) 
		{
			std::cerr << "[ObjLoader] Failed to load model: "
					  << path
					  << std::endl;
			Mesh emptyMesh;
			meshCache[cacheKey] = emptyMesh;
			return meshCache[cacheKey];
		}

		Mesh mesh = UploadToGPU(vertices, indices);
		meshCache[cacheKey] = mesh;
		return meshCache[cacheKey];
	}

	static void ClearCache() 
	{
		for (auto& pair : meshCache) 
		{
			pair.second.destroy();
		}
		meshCache.clear();
	}

private:
	struct FaceCorner 
	{
		int v = -1;
		int vn = -1;
		int vt = -1;
	};

	static int ResolveIndex(
		int rawIndex, 
		int size) 
	{
		if (rawIndex > 0) 
		{
			int idx = rawIndex - 1;
			return (idx < size) 
						? idx 
						: -1;
		}
		if (rawIndex < 0) 
		{
			int idx = size + rawIndex;
			return (idx >= 0 && idx < size) 
						? idx 
						: -1;
		}
		return -1;
	}

	static bool TryParseInt(
		const std::string& str,
		int& outValue) 
	{
		if (str.empty()) 
		{
			return false;
		}

		char* endPtr = nullptr;
		long value = std::strtol(str.c_str(), &endPtr, 10);
		if (endPtr == str.c_str() 
		|| *endPtr != '\0') 
		{
			return false;
		}

		outValue = static_cast<int>(value);
		return true;
	}

	static bool ParseCornerToken(
		const std::string& token,
		int vCount,
		int vtCount,
		int vnCount,
		FaceCorner& outCorner) 
	{
		size_t firstSlash = token.find('/');
		std::string vStr = (firstSlash != std::string::npos)
								? token.substr(0, firstSlash)
								: token;

		int rawV = 0;
		if (!TryParseInt(vStr, rawV)) 
		{
			return false;
		}

		outCorner.v = ResolveIndex(rawV, vCount);
		if (outCorner.v < 0) 
		{
			return false;
		}

		outCorner.vt = -1;
		outCorner.vn = -1;

		if (firstSlash == std::string::npos) 
		{
			return true;
		}

		size_t secondSlash = token.find('/', firstSlash + 1);
		std::string vtStr = (secondSlash != std::string::npos)
								? token.substr(firstSlash + 1, secondSlash - (firstSlash + 1))
								: token.substr(firstSlash + 1);

		if (!vtStr.empty()) 
		{
			int rawVt = 0;
			if (!TryParseInt(vtStr, rawVt)) 
			{
				return false;
			}
			outCorner.vt = ResolveIndex(rawVt, vtCount);
			if (outCorner.vt < 0) 
			{
				return false;
			}
		}

		if (secondSlash != std::string::npos) 
		{
			std::string vnStr = token.substr(secondSlash + 1);
			if (!vnStr.empty()) 
			{
				int rawVn = 0;
				if (!TryParseInt(vnStr, rawVn)) 
				{
					return false;
				}
				outCorner.vn = ResolveIndex(rawVn, vnCount);
				if (outCorner.vn < 0) 
				{
					return false;
				}
			}
		}

		return true;
	}

	static bool LoadAlternativeObj(
		const std::string& path,
		std::vector<Vertex>& outVertices,
		std::vector<unsigned int>& outIndices) 
	{
		std::ifstream file(path, std::ios::in);
		if (!file.is_open() 
		  || file.bad()) 
		{
			std::cerr << "[AltObjLoader] Cannot open file: "
					  << path
					  << std::endl;
			return false;
		}

		std::vector<glm::vec3> positions;
		std::vector<glm::vec2> texCoords;
		std::vector<glm::vec3> normals;
		std::string currentObjectName = "default";

		std::string line;
		size_t lineNum = 0;

		while (std::getline(file, line)) 
		{
			++lineNum;
			if (file.bad()) 
			{
				std::cerr << "[AltObjLoader] I/O read error on line "
						  << lineNum
						  << std::endl;
				return false;
			}

			if (!line.empty() 
			  && line.back() == '\r') 
			{
				line.pop_back();
			}
			size_t firstNonSpace = line.find_first_not_of(" \t");
			if (firstNonSpace == std::string::npos) 
			{
				continue;
			}

			line = line.substr(firstNonSpace);

			if (line[0] == '#') 
			{
				continue;
			}

			std::istringstream iss(line);
			std::string prefix;
			if (!(iss >> 
				prefix)) 
			{
				continue;
			}

			if (prefix == "o") 
			{
				std::string objName;
				if (iss >> 
					objName) 
				{
					currentObjectName = objName;
				}
			}
			else if (prefix == "v") 
			{
				float x, y, z;
				if (iss >> 
					x >> 
					y >> 
					z) 
				{
					positions.emplace_back(x, y, z);
				}
				else 
				{
					std::cerr << "[AltObjLoader] Warning: invalid 'v' at line "
							  << lineNum
							  << " (ignored)\n";
				}
			}
			else if (prefix == "vt") 
			{
				float u = 0.0f, v = 0.0f;
				if (iss >> 
					u >> 
					v) 
				{
					texCoords.emplace_back(u, v);
				}
				else 
				{
					std::cerr << "[AltObjLoader] Warning: invalid 'vt' at line "
							  << lineNum
							  << " (ignored)\n";
				}
			}
			else if (prefix == "vn") 
			{
				float nx, ny, nz;
				if (iss >> 
					nx >> 
					ny >> 
					nz) 
				{
					normals.emplace_back(nx, ny, nz);
				}
				else 
				{
					std::cerr << "[AltObjLoader] Warning: malformed 'vn' at line "
							  << lineNum
							  << " (ignored)\n";
				}
			}
			else if (prefix == "f") 
			{
				std::vector<FaceCorner> corners;
				std::string token;
				bool faceValid = true;

				while (iss >> 
					   token) 
				{
					if (token[0] == '#') 
					{
						break;
					}

					FaceCorner corner;
					if (!ParseCornerToken(token, static_cast<int>(positions.size()), static_cast<int>(texCoords.size()), static_cast<int>(normals.size()), corner)) 
					{
						faceValid = false;
						break;
					}

					corners.push_back(corner);
				}

				if (!faceValid 
				  || corners.size() < 3) 
				{
					std::cerr << "[AltObjLoader] Warning: invalid 'f' at line "
							  << lineNum
							  << " (ignored)\n";
					continue;
				}

				glm::vec3 faceFallbackNormal(0.0f, 1.0f, 0.0f);
				glm::vec3 edge1 = positions[corners[1].v] - positions[corners[0].v];
				glm::vec3 edge2 = positions[corners[2].v] - positions[corners[0].v];
				glm::vec3 crossN = glm::cross(edge1, edge2);
				float lenSq = glm::dot(crossN, crossN);
				if (lenSq > 1e-12f) 
				{
					faceFallbackNormal = glm::normalize(crossN);
				}

				for (size_t i = 1; i + 1 < corners.size(); ++i) 
				{
					const FaceCorner triangle[3] = 
					{ 
						corners[0], 
						corners[i], 
						corners[i + 1] 
					};

					for (int corner = 0; corner < 3; ++corner) 
					{
						Vertex vertex{};
						vertex.position = positions[triangle[corner].v];
						vertex.texCoord = (triangle[corner].vt >= 0) 
											? texCoords[triangle[corner].vt] 
											: glm::vec2(0.0f, 0.0f);
						vertex.normal = (triangle[corner].vn >= 0) 
											? normals[triangle[corner].vn] 
											: faceFallbackNormal;

						unsigned int newIdx = static_cast<unsigned int>(outVertices.size());
						outVertices.push_back(vertex);
						outIndices.push_back(newIdx);
					}
				}
			}
		}

		if (positions.empty() 
		 || outIndices.empty()) 
		{
			std::cerr << "[AltObjLoader] No valid mesh geometry in '"
					  << path
					  << "' (object: "
					  << currentObjectName
					  << ")\n";
			return false;
		}

		return true;
	}

	static bool LoadTinyObj(
		const std::string& path,
		std::vector<Vertex>& outVertices,
		std::vector<unsigned int>& outIndices) 
	{
		tinyobj::attrib_t attrib;
		std::vector<tinyobj::shape_t> shapes;
		std::vector<tinyobj::material_t> materials;
		std::string warn, err;

		bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, path.c_str(), nullptr, true);

		if (!warn.empty()) 
		{
			std::cout << "[ObjLoader] Warning: "
					  << warn
					  << std::endl;
		}
		if (!err.empty()) 
		{
			std::cerr << "[ObjLoader] Error: "
					  << err
					  << std::endl;
		}
		if (!ret) 
		{
			std::cerr << "[ObjLoader] Failed to load/parse .obj file: "
					  << path
					  << std::endl;
			return false;
		}

		for (const auto& shape : shapes) 
		{
			size_t indexOffset = 0;
			for (size_t f = 0; f < shape.mesh.num_face_vertices.size(); f++) 
			{
				int fv = shape.mesh.num_face_vertices[f];

				for (size_t v = 0; v < fv; v++) 
				{
					tinyobj::index_t idx = shape.mesh.indices[indexOffset + v];
					Vertex vertex{};

					if (idx.vertex_index >= 0
					 && static_cast<size_t>(3 * idx.vertex_index + 2) < attrib.vertices.size()) 
					{
						vertex.position = glm::vec3(
							attrib.vertices[3 * idx.vertex_index],
							attrib.vertices[3 * idx.vertex_index + 1],
							attrib.vertices[3 * idx.vertex_index + 2]
						);
					}
					if (idx.normal_index >= 0
					 && static_cast<size_t>(3 * idx.normal_index + 2) < attrib.normals.size()) 
					{
						vertex.normal = glm::vec3(
							attrib.normals[3 * idx.normal_index],
							attrib.normals[3 * idx.normal_index + 1],
							attrib.normals[3 * idx.normal_index + 2]
						);
					}
					else 
					{
						vertex.normal = glm::vec3(0.0f, 1.0f, 0.0f);
					}
					if (idx.texcoord_index >= 0
					 && static_cast<size_t>(2 * idx.texcoord_index + 1) < attrib.texcoords.size()) 
					{
						vertex.texCoord = glm::vec2(
							attrib.texcoords[2 * idx.texcoord_index],
							attrib.texcoords[2 * idx.texcoord_index + 1]
						);
					}
					else 
					{
						vertex.texCoord = glm::vec2(0.0f, 0.0f);
					}
					outVertices.push_back(vertex);
					outIndices.push_back(static_cast<unsigned int>(outIndices.size()));
				}

				indexOffset += fv;
			}
		}

		return !outVertices.empty()
			&& !outIndices.empty();
	}

	static Mesh UploadToGPU(
		const std::vector<Vertex>& vertices,
		const std::vector<unsigned int>& indices) 
	{
		Mesh mesh;
		mesh.indexCount = static_cast<unsigned int>(indices.size());
		mesh.isLoaded = true;

		glGenVertexArrays(1, &mesh.VAO);
		glGenBuffers(1, &mesh.VBO);
		glGenBuffers(1, &mesh.EBO);

		glBindVertexArray(mesh.VAO);
		glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.EBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoord));
		glEnableVertexAttribArray(2);

		glBindVertexArray(0);
		return mesh;
	}

	static std::unordered_map<std::string, Mesh> meshCache;
};

std::unordered_map<std::string, Mesh> ObjLoader::meshCache;
ObjLoader::LoaderMode ObjLoader::currentLoaderMode = ObjLoader::LoaderMode::Standard;