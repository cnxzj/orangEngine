#include "Scene.hpp"
namespace doro {
	Node* Scene::createNode(const std::string& name, Node* parent) {
		auto node = std::make_unique<Node>();
		node->name = name;
		node->parent = parent;
		Node* rawPtr = node.get();

		if (parent) {
			parent->children.push_back(std::move(node));
		}
		else
		{
			rootNodes.push_back(std::move(node));
		}
		return rawPtr;
	};
	void Scene::collectRenderables(std::vector<Renderable>& outList) const {
		outList.clear();
		for (auto& root : rootNodes) {
			collectRecursive(root.get(), glm::mat4(1.0f), outList);
		}
	};
	void Scene::collectRecursive(Node* node, const glm::mat4& parentWorld, std::vector<Renderable>& outList)const {
		glm::mat4 world = parentWorld * node->localTransform;
		if (node->meshIndex != -1) {
			Renderable r;
			r.worldMatrix = world;
			r.meshIndex = node->meshIndex;
			if (node->meshIndex < (int)meshes.size()) {
				r.materialIndex = meshes[node->meshIndex].materialIndex;
			}
			else {
				r.materialIndex = -1;
			}
			outList.push_back(r);
		}
		for (auto& child : node->children) {
			collectRecursive(child.get(), world, outList);
		}
	};
}