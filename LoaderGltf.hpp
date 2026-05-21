#pragma once
#include"Scene.hpp"
#include <memory>
#include<unordered_map>
#include<cgltf.h>
namespace doro {
	class LoaderGltf
	{
	public:
		static std::unique_ptr<Scene> loadFromFile(const std::string& path);
	private:
		static cgltf_data* parseFile(const std::string& path);					//解析gltf文件
		static void extractMeshes(cgltf_data* data, Scene& scene);			    //加载网格信息
		static void extractMaterials(cgltf_data* data, Scene& scene);			//加载材质信息
		static void extractCameras(cgltf_data* data, Scene& scene);				//加载相机信息
		static void buildNodeTree(cgltf_data* data, Scene& scene);				//构建节点树

		static void processNode(cgltf_node* node, Node* parent, Scene& scene,
			const std::unordered_map<cgltf_mesh*, int>& meshMap,
			const std::unordered_map<cgltf_camera*, int>& cameraMap);
	};
}

