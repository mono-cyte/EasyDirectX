#ifndef INDEXBUILDER_HPP
#define INDEXBUILDER_HPP

#include <vector>
#include <algorithm>
#include <cmath>

class AutomaticIndexBuilder {
  public:
	struct Face {
		std::vector<UINT> vertices;
	};

	static std::vector<UINT> buildCubeIndicesAdvanced(const float coords[8][3]) {
		std::vector<UINT> indices;

		// 识别立方体的面
		auto faces = identifyCubeFaces(coords);

		// 为每个面生成三角形索引
		for (const auto& face : faces) {
			// 将四边形面分割为三角形
			triangulateFace(face, indices);
		}

		return indices;
	}

  private:
	static std::vector<Face> identifyCubeFaces(const float coords[8][3]) {
		std::vector<Face> faces;

		// 根据坐标相似性识别面
		// 找到具有相同X、Y或Z坐标的顶点组

		// X方向的面（左面和右面）
		Face leftFace, rightFace;
		for (int i = 0; i < 8; i++) {
			if (std::abs(coords[i][0] - (-0.5f)) < 0.001f) {
				leftFace.vertices.push_back(i);
			} else if (std::abs(coords[i][0] - 0.5f) < 0.001f) {
				rightFace.vertices.push_back(i);
			}
		}

		// Y方向的面（顶面和底面）
		Face topFace, bottomFace;
		for (int i = 0; i < 8; i++) {
			if (std::abs(coords[i][1] - 0.5f) < 0.001f) {
				topFace.vertices.push_back(i);
			} else if (std::abs(coords[i][1] - (-0.5f)) < 0.001f) {
				bottomFace.vertices.push_back(i);
			}
		}

		// Z方向的面（前面和后面）
		Face frontFace, backFace;
		for (int i = 0; i < 8; i++) {
			if (std::abs(coords[i][2] - 0.5f) < 0.001f) {
				frontFace.vertices.push_back(i);
			} else if (std::abs(coords[i][2] - (-0.5f)) < 0.001f) {
				backFace.vertices.push_back(i);
			}
		}

		// 对面的顶点进行排序以确保正确的三角剖分
		sortFaceVertices(leftFace, coords);
		sortFaceVertices(rightFace, coords);
		sortFaceVertices(topFace, coords);
		sortFaceVertices(bottomFace, coords);
		sortFaceVertices(frontFace, coords);
		sortFaceVertices(backFace, coords);

		faces.push_back(frontFace);
		faces.push_back(backFace);
		faces.push_back(leftFace);
		faces.push_back(rightFace);
		faces.push_back(topFace);
		faces.push_back(bottomFace);

		return faces;
	}

	static void sortFaceVertices(Face& face, const float coords[8][3]) {
		// 简单的排序实现，按顶点索引排序
		std::sort(face.vertices.begin(), face.vertices.end());
	}

	static void triangulateFace(const Face& face, std::vector<UINT>& indices) {
		if (face.vertices.size() == 4) {
			// 四边形面分割为两个三角形
			indices.push_back(face.vertices[0]);
			indices.push_back(face.vertices[1]);
			indices.push_back(face.vertices[2]);

			indices.push_back(face.vertices[0]);
			indices.push_back(face.vertices[2]);
			indices.push_back(face.vertices[3]);
		}
	}
};

#endif