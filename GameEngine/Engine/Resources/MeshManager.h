#pragma once

#include <glm/glm.hpp>
#include <glad/glad.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <iostream>
#include <utility>
#include <cmath>
#include <cstddef>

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
		std::cout << "[Mesh] Destroying mesh (VAO: " 
				  << VAO
				  << ", VBO: " 
				  << VBO
				  << ", EBO: " 
				  << EBO
				  << ", indices: " 
				  << indexCount 
				  << ")" 
				  << std::endl;
		if (VAO != 0) 
		{
			glDeleteVertexArrays(1, &VAO);
			std::cout << "[Mesh] Deleted VAO: " 
					  << VAO 
					  << std::endl;
		}
		if (VBO != 0) 
		{
			glDeleteBuffers(1, &VBO);
			std::cout << "[Mesh] Deleted VBO: "
					  << VBO
					  << std::endl;
		}
		if (EBO != 0) 
		{
			glDeleteBuffers(1, &EBO);
			std::cout << "[Mesh] Deleted EBO: "
					  << EBO
					  << std::endl;
		}
		VAO = VBO = EBO = 0;
		indexCount = 0;
		isLoaded = false;
	}
};

class ObjLoader 
{
public:
	static std::unordered_map<std::string, Mesh>& GetCache()
	{
		static std::unordered_map<std::string, Mesh> meshCache;
		return meshCache;
	}
	static std::string ResolveModelPath(
		const std::string& rawPath)
	{
		const std::string expectedFolder = "Assets/Models/";
		if (rawPath.empty())
		{
			std::cerr << "[ObjLoader] Warning: ResolveModelPath received empty path" 
					  << std::endl;
			return "";
		}
		std::string resolved = rawPath;
		for (char& character : resolved)
		{
			if (character == '\\')
			{
				character = '/';
			}
		}
		size_t lastSlash = resolved.find_last_of('/');
		if (lastSlash == std::string::npos)
		{
			resolved = expectedFolder + resolved;
		}
		std::cout << "[ObjLoader] Resolved model path: '" 
				  << rawPath
				  << "': '" 
				  << resolved 
				  << "'" 
				  << std::endl;
		return resolved;
	}

	static const Mesh& LoadModel(
		const std::string& rawPath) 
	{
		std::string resolvedPath = ResolveModelPath(rawPath);
		auto& cache = GetCache();

		if (resolvedPath.empty())
		{
			std::cerr << "[ObjLoader] ERROR: LoadModel called with empty resolved path"
					  << std::endl;
			static Mesh emptyFallback{};
			return emptyFallback;
		}
		auto cached = cache.find(resolvedPath);
		if (cached != cache.end()) 
		{
			std::cout << "[ObjLoader] Cache HIT for model: '" 
					  << resolvedPath
					  << "' (VAO: " 
					  << cached->second.VAO
					  << ", indices: " 
					  << cached->second.indexCount 
					  << ")" 
					  << std::endl;
			return cached->second;
		}
		std::cout << "[ObjLoader] Cache MISS. Loading OBJ model: '"
				  << resolvedPath 
				  << "'" 
				  << std::endl;
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;
		bool ok = ParseObj(resolvedPath, vertices, indices);

		if (!ok 
		 || vertices.empty()
		 || indices.empty()) 
		{
			std::cerr << "[ObjLoader] ERROR: Failed to parse OBJ model: '"
					  << resolvedPath 
					  << "' (ok=" 
					  << ok
					  << ", vertices=" 
					  << vertices.size()
					  << ", indices=" 
					  << indices.size() 
					  << ")" 
					  << std::endl;
			Mesh emptyMesh;
			cache[resolvedPath] = emptyMesh;
			return cache[resolvedPath];
		}
		std::cout << "[ObjLoader] Parsed " 
				  << vertices.size() 
				  << " vertices and " 
				  << indices.size() 
				  << " indices for: '" 
				  << resolvedPath
				  << "'"
				  << std::endl;
		Mesh mesh = UploadToGPU(vertices, indices);
		cache[resolvedPath] = mesh;
		std::cout << "[ObjLoader] Cached mesh for '" 
				  << resolvedPath
				  << "' (total cached: " 
				  << cache.size() 
				  << ")" 
				  << std::endl;
		return cache[resolvedPath];
	}

	static void ClearCache() 
	{
		auto& cache = GetCache();
		std::cout << "[ObjLoader] Clearing mesh cache (entries: " 
				  << cache.size() 
				  << ")" 
				  << std::endl;
		for (auto& [path, mesh] : cache)
		{
			std::cout << "[ObjLoader] Releasing cached mesh: '" 
					  << path 
					  << "'" 
					  << std::endl;
			mesh.destroy();
		}
		cache.clear();
		std::cout << "[ObjLoader] Mesh cache cleared" 
				  << std::endl;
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
			if (idx < size)
			{
				return idx;
			}
			std::cerr << "[ObjLoader] Warning: Positive index out of bounds (raw="
					  << rawIndex 
					  << ", size=" 
					  << size 
					  << ")" 
					  << std::endl;
			return -1;
		}
		if (rawIndex < 0) 
		{
			int idx = size + rawIndex;
			if (idx >= 0 && idx < size)
			{
				return idx;
			}
			std::cerr << "[ObjLoader] Warning: Negative index out of bounds (raw="
					  << rawIndex 
					  << ", resolved=" 
					  << idx 
					  << ", size=" 
					  << size 
					  << ")" 
					  << std::endl;
			return -1;
		}
		std::cerr << "[ObjLoader] Warning: Zero OBJ index is invalid" 
				  << std::endl;
		return -1;
	}

	static bool TryParseInt(
		const std::string& str,
		int& outValue) 
	{
		if (str.empty()) 
		{
			std::cerr << "[ObjLoader] Warning: TryParseInt received empty token" 
					  << std::endl;
			return false;
		}
		char* endPtr = nullptr;
		long value = std::strtol(str.c_str(), &endPtr, 10);
		if (endPtr == str.c_str() 
		|| *endPtr != '\0') 
		{
			std::cerr << "[ObjLoader] Warning: TryParseInt failed on token '" 
					  << str 
					  << "'" 
					  << std::endl;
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
			std::cerr << "[ObjLoader] Warning: Invalid vertex index in face token '"
					  << token 
					  << "'" 
					  << std::endl;
			return false;
		}
		outCorner.v = ResolveIndex(rawV, vCount);
		if (outCorner.v < 0) 
		{
			std::cerr << "[ObjLoader] Warning: Unresolved vertex index in token '"
					  << token 
					  << "'" 
					  << std::endl;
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
				std::cerr << "[ObjLoader] Warning: Invalid texcoord index in token '"
						  << token 
						  << "'" 
						  << std::endl;
				return false;
			}
			outCorner.vt = ResolveIndex(rawVt, vtCount);
			if (outCorner.vt < 0) 
			{
				std::cerr << "[ObjLoader] Warning: Unresolved texcoord index in token '"
						  << token 
						  << "'" 
						  << std::endl;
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
					std::cerr << "[ObjLoader] Warning: Invalid normal index in token '"
							  << token 
							  << "'" 
							  << std::endl;
					return false;
				}
				outCorner.vn = ResolveIndex(rawVn, vnCount);
				if (outCorner.vn < 0) 
				{
					std::cerr << "[ObjLoader] Warning: Unresolved normal index in token '"
							  << token 
							  << "'" 
							  << std::endl;
					return false;
				}
			}
		}
		return true;
	}

	static bool ParseObj(
		const std::string& path,
		std::vector<Vertex>& outVertices,
		std::vector<unsigned int>& outIndices) 
	{
		std::ifstream file(path, std::ios::in);
		if (!file.is_open() 
		  || file.bad()) 
		{
			std::cerr << "[ObjLoader] ERROR: Cannot open OBJ file: '" 
					  << path 
					  << "'"
					  << std::endl;
			return false;
		}
		std::vector<glm::vec3> positions;
		std::vector<glm::vec2> texCoords;
		std::vector<glm::vec3> normals;
		std::vector<FaceCorner> corners;
		std::string currentObjectName = "default";
		std::string line;
		size_t lineNum = 0;
		size_t faceCount = 0;
		while (std::getline(file, line)) 
		{
			++lineNum;
			if (file.bad()) 
			{
				std::cerr << "[ObjLoader] ERROR: I/O read error in '" 
						  << path
						  << "' on line " 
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
			std::istringstream iss(line.c_str() + firstNonSpace);
			std::string prefix;
			if (!(iss >> 
				prefix)) 
			{
				continue;
			}
			if (prefix[0] == '#')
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
					std::cout << "[ObjLoader] Object group: " 
							  << currentObjectName 
							  << " (line " 
							  << lineNum 
							  << ")" 
							  << std::endl;
				}
				else
				{
					std::cerr << "[ObjLoader] Warning: Empty 'o' name at line "
							  << lineNum 
							  << std::endl;
				}
			}
			else if (prefix == "v") 
			{
				float x = 0.0f, y = 0.0f, z = 0.0f;
				if (iss >>
					x >> 
					y >> 
					z) 
				{
					positions.emplace_back(x, y, z);
				}
				else 
				{
					std::cerr << "[ObjLoader] Warning: Malformed 'v' at line "
							  << lineNum 
							  << " in '" 
							  << path 
							  << "' (ignored)" 
							  << std::endl;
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
					std::cerr << "[ObjLoader] Warning: Malformed 'vt' at line "
							  << lineNum
							  << " in '" 
							  << path
							  << "' (ignored)" 
							  << std::endl;
				}
			}
			else if (prefix == "vn") 
			{
				float nx = 0.0f, ny = 0.0f, nz = 0.0f;
				if (iss >>
					nx >> 
					ny >> 
					nz) 
				{
					normals.emplace_back(nx, ny, nz);
				}
				else 
				{
					std::cerr << "[ObjLoader] Warning: Malformed 'vn' at line "
							  << lineNum 
							  << " in '" 
							  << path 
							  << "' (ignored)" 
							  << std::endl;
				}
			}
			else if (prefix == "f") 
			{
				corners.clear();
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
					if (!ParseCornerToken(
						token, 
						static_cast<int>(positions.size()), 
						static_cast<int>(texCoords.size()), 
						static_cast<int>(normals.size()), 
						corner)) 
					{
						faceValid = false;
						break;
					}
					corners.push_back(corner);
				}
				if (!faceValid 
				  || corners.size() < 3) 
				{
					std::cerr << "[ObjLoader] Warning: Invalid or degenerate face at line "
							  << lineNum 
							  << " (corners: " 
							  << corners.size()
							  << ", valid: " 
							  << faceValid 
							  << ") in '" 
							  << path 
							  << "'" 
							  << std::endl;
					continue;
				}
				glm::vec3 faceFallbackNormal(0.0f, 1.0f, 0.0f);
				glm::vec3 edge1 = positions[corners[1].v] - positions[corners[0].v];
				glm::vec3 edge2 = positions[corners[2].v] - positions[corners[0].v];
				glm::vec3 crossN = glm::cross(edge1, edge2);
				float lenSq = glm::dot(crossN, crossN);
				if (lenSq > 1e-12f) 
				{
					faceFallbackNormal = crossN / std::sqrt(lenSq);
				}
				else
				{
					std::cerr << "[ObjLoader] Warning: Near-zero face normal length at line "
							  << lineNum 
							  << ", using fallback (0, 1, 0)" 
							  << std::endl;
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
				++faceCount;
			}
		}
		std::cout << "[ObjLoader] Finished scanning '" 
				  << path
				  << "' (" 
				  << lineNum 
				  << " lines, object: '" 
				  << currentObjectName
				  << "', v=" 
				  << positions.size()
				  << ", vt=" 
				  << texCoords.size()
				  << ", vn=" 
				  << normals.size()
				  << ", faces=" 
				  << faceCount
				  << ", outVertices=" 
				  << outVertices.size()
				  << ", outIndices=" 
				  << outIndices.size() 
				  << ")" 
				  << std::endl;
		if (positions.empty() 
		 || outIndices.empty()) 
		{
			std::cerr << "[ObjLoader] ERROR: No valid mesh geometry found in '"
					  << path 
					  << "' (object: '" 
					  << currentObjectName 
					  << "')" 
					  << std::endl;
			return false;
		}
		return true;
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
		std::cout << "[ObjLoader] Allocated GPU buffers: VAO: " 
				  << mesh.VAO
				  << ", VBO: " 
				  << mesh.VBO
				  << ", EBO: " 
				  << mesh.EBO 
				  << std::endl;
		glBindVertexArray(mesh.VAO);
		glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
		glBufferData(
			GL_ARRAY_BUFFER, 
			vertices.size() * sizeof(Vertex), 
			vertices.data(), 
			GL_STATIC_DRAW);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.EBO);
		glBufferData(
			GL_ELEMENT_ARRAY_BUFFER, 
			indices.size() * sizeof(unsigned int), 
			indices.data(), 
			GL_STATIC_DRAW);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoord));
		glEnableVertexAttribArray(2);
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
		std::cout << "[ObjLoader] Uploaded mesh to GPU: VAO: " 
				  << mesh.VAO
				  << ", vertices: " 
				  << vertices.size()
				  << ", indices: " 
				  << mesh.indexCount 
				  << std::endl;
		return mesh;
	}
};