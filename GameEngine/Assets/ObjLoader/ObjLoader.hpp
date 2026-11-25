#pragma once

#include <glm/glm.hpp>
#include <glad/glad.h>

#include <string>
#include <vector>
#include <unordered_map>
#include <iostream>
#include <utility>

#define TINYOBJLOADER_IMPLEMENTATION
#define FASTFLOAT_CONSTEXPR20
#include "tiny_obj_loader.h"

struct Vertex {
	glm::vec3 position;
	glm::vec3 normal;
	glm::vec2 texCoord;
};

struct Mesh {
	unsigned int VAO = 0;
	unsigned int VBO = 0;
	unsigned int EBO = 0;
	unsigned int indexCount = 0;
	bool isLoaded = false;
};

class ObjLoader {
public:
	enum class LoaderMode {
		Standard = 0,
		Alternative = 1
	};

	static LoaderMode currentLoaderMode;

	static Mesh& LoadModel(const std::string& path) {
		std::string cacheKey = path + (currentLoaderMode == LoaderMode::Alternative ? "#alt" : "#std");

		if (meshCache.find(cacheKey) != meshCache.end()) {
			return meshCache[cacheKey];
		}

		std::cout << "[ObjLoader] Loading model: " << path << std::endl;
		if (currentLoaderMode == LoaderMode::Alternative) {
			std::cout << "[ObjLoader] Using alternative loader." << std::endl;
		}
		else {
			std::cout << "[ObjLoader] Using standard loader." << std::endl;
		}

		tinyobj::attrib_t attrib;
		std::vector<tinyobj::shape_t> shapes;
		std::vector<tinyobj::material_t> materials;
		std::string warn, err;

		bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, path.c_str(), nullptr, true);

		if (!warn.empty()) {
			std::cout << "[ObjLoader] Warning: " << warn << std::endl;
		}
		if (!err.empty()) {
			std::cerr << "[ObjLoader] Error: " << err << std::endl;
		}
		if (!ret) {
			std::cerr << "[ObjLoader] Failed to load/parse .obj file: " << path << std::endl;
			Mesh emptyMesh;
			meshCache[path] = emptyMesh;
			return meshCache[path];
		}

		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		for (const auto& shape : shapes) {
			size_t indexOffset = 0;
			for (size_t f = 0; f < shape.mesh.num_face_vertices.size(); f++) {
				int fv = shape.mesh.num_face_vertices[f];

				for (size_t v = 0; v < fv; v++) {
					tinyobj::index_t idx = shape.mesh.indices[indexOffset + v];
					Vertex vertex{};

					if (idx.vertex_index >= 0) {
						vertex.position = glm::vec3(
							attrib.vertices[3 * idx.vertex_index],
							attrib.vertices[3 * idx.vertex_index + 1],
							attrib.vertices[3 * idx.vertex_index + 2]
						);
					}
					if (idx.normal_index >= 0) {
						vertex.normal = glm::vec3(
							attrib.normals[3 * idx.normal_index],
							attrib.normals[3 * idx.normal_index + 1],
							attrib.normals[3 * idx.normal_index + 2]
						);
					}
					else {
						vertex.normal = glm::vec3(0.0f, 1.0f, 1.0f);
					}
					if (idx.texcoord_index >= 0) {
						vertex.texCoord = glm::vec2(
							attrib.texcoords[2 * idx.texcoord_index],
							attrib.texcoords[2 * idx.texcoord_index + 1]
						);
					}
					else {
						vertex.texCoord = glm::vec2(0.0f, 0.0f);
					}
					vertices.push_back(vertex);
					indices.push_back(static_cast<unsigned int>(indices.size()));
				}

				indexOffset += fv;
			}
		}

		if (currentLoaderMode == LoaderMode::Alternative) {
			for (size_t i = 0; i + 2 < indices.size(); i += 3) {
				std::swap(indices[i + 1], indices[i + 2]);
			}
		}

		if (vertices.empty() || indices.empty()) {
			std::cerr << "[ObjLoader] No valid geometry found in model: " << path << std::endl;
		}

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

		meshCache[cacheKey] = mesh;
		return meshCache[cacheKey];
	}

private:
	static std::unordered_map<std::string, Mesh> meshCache;
};

std::unordered_map<std::string, Mesh> ObjLoader::meshCache;
ObjLoader::LoaderMode ObjLoader::currentLoaderMode = ObjLoader::LoaderMode::Standard;