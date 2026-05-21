#pragma once
#include"SceneStruct.hpp"

namespace doro {
	class Scene
	{
	public:
		std::vector<std::unique_ptr<Node>> rootNodes;
		std::vector<MeshData> meshes;
		std::vector<Material> materials;
		std::vector<Camera> cameras;
		std::vector<Light> lights;

		Node* createNode(const std::string& name, Node* parent = nullptr);
		
		//收集所有可渲染对象：{世界矩阵, 网格索引, 材质索引}
		struct Renderable
		{
			glm::mat4 worldMatrix;
			int meshIndex;
			int materialIndex;
		};
		void collectRenderables(std::vector<Renderable>& outList) const;
	private:
		void collectRecursive(Node* node, const glm::mat4& parentWorld, std::vector<Renderable>& outList)const;
	};
}

