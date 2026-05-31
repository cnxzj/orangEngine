#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include<iostream>

#include "LoaderGltf.hpp"
namespace doro {
	std::unique_ptr<Scene> LoaderGltf::loadFromFile(const std::string& path) {
        cgltf_data* rawData = parseFile(path);

        auto deleter = [](cgltf_data* d) { cgltf_free(d); };
        std::unique_ptr<cgltf_data, decltype(deleter)> data(rawData, deleter);

        auto scene = std::make_unique<Scene>();
        extractMeshes(data.get(), *scene);
        extractMaterials(data.get(), *scene);
        extractCameras(data.get(), *scene);
        buildNodeTree(data.get(), *scene);

        return scene;
	};
	cgltf_data* LoaderGltf::parseFile(const std::string& path) {
        cgltf_options options = {};
        cgltf_data* data = nullptr;
        cgltf_result res = cgltf_parse_file(&options, path.c_str(), &data);
        if (res != cgltf_result_success) {
            throw std::runtime_error("解析gltf失败: " + path);
        }
        res = cgltf_load_buffers(&options, data, path.c_str());
        if (res != cgltf_result_success) {
            cgltf_free(data);
            throw std::runtime_error("加载缓冲区失败: " + path);
        }
        return data;
	};
    void LoaderGltf::extractMeshes(cgltf_data* data, Scene& scene) {
        for (cgltf_size i = 0; i < data->meshes_count; ++i) {
            cgltf_mesh& mesh = data->meshes[i];
            for (cgltf_size p = 0; p < mesh.primitives_count; ++p) {
                cgltf_primitive& prim = mesh.primitives[p];
                MeshData meshData;

                cgltf_size vertexCount = 0;
                if (prim.attributes_count > 0) {
                    vertexCount = prim.attributes[0].data->count;
                }
                meshData.vertices.resize(vertexCount);
                // 读取顶点属性
                for (cgltf_size a = 0; a < prim.attributes_count; ++a) {
                    cgltf_attribute& attr = prim.attributes[a];
                    cgltf_accessor* accessor = attr.data;

                    if (attr.type == cgltf_attribute_type_position) {
                        for (cgltf_size v = 0; v < accessor->count; ++v) {
                            if (v < meshData.vertices.size())
                                cgltf_accessor_read_float(accessor, v,&meshData.vertices[v].position.x, 3);        //位置
                        }
                    }
                    else if (attr.type == cgltf_attribute_type_normal) {
                        for (cgltf_size v = 0; v < accessor->count; ++v) {
                            if (v < meshData.vertices.size())
                                cgltf_accessor_read_float(accessor, v,&meshData.vertices[v].normal.x, 3);         //法线
                        }
                    }
                    else if (attr.type == cgltf_attribute_type_texcoord) {
                        for (cgltf_size v = 0; v < accessor->count; ++v) {
                            if (v < meshData.vertices.size())
                                cgltf_accessor_read_float(accessor, v,&meshData.vertices[v].texCoord.x, 2);       //纹理坐标
                        }
                    }
                }
                // 读取索引
                if (prim.indices) {
                    cgltf_accessor* idxAccessor = prim.indices;
                    meshData.indices.resize(idxAccessor->count);
                    for (cgltf_size idx = 0; idx < idxAccessor->count; ++idx) {
                        meshData.indices[idx] =
                            static_cast<uint32_t>(cgltf_accessor_read_index(idxAccessor, idx));
                    }
                }
                meshData.materialIndex = -1;                    // 稍后加载材质时通过材质指针映射
                scene.meshes.push_back(std::move(meshData));
            }
        }
    };
    void LoaderGltf::extractMaterials(cgltf_data* data, Scene& scene) {
        for (cgltf_size i = 0; i < data->materials_count; ++i) {
            cgltf_material& mat = data->materials[i];
            Material material;
            material.name = mat.name ? mat.name : "";
            material.baseColorFactor =
                glm::make_vec4(mat.pbr_metallic_roughness.base_color_factor);
            material.metallicFactor = mat.pbr_metallic_roughness.metallic_factor;
            material.roughnessFactor = mat.pbr_metallic_roughness.roughness_factor;
            material.aoTexture = mat.occlusion_texture.texture->image->uri;
            material.emissiveTexture = mat.emissive_texture.texture->image->uri;
            scene.materials.push_back(std::move(material));
        }

        // 建立材质索引映射
        // 因为上面网格和材质都已按顺序添加，我们可以通过原始 cgltf 材质指针来查找索引
        std::unordered_map<cgltf_material*, int> materialPtrToIndex;
        for (cgltf_size i = 0; i < data->materials_count; ++i) {
            materialPtrToIndex[&data->materials[i]] = static_cast<int>(i);
        }
        // 遍历所有网格，设置正确的 materialIndex
        cgltf_size meshIdx = 0;
        for (cgltf_size i = 0; i < data->meshes_count; ++i) {
            for (cgltf_size p = 0; p < data->meshes[i].primitives_count; ++p) {
                cgltf_material* mat = data->meshes[i].primitives[p].material;
                if (mat) {
                    auto it = materialPtrToIndex.find(mat);
                    if (it != materialPtrToIndex.end())
                        scene.meshes[meshIdx].materialIndex = it->second;
                }
                meshIdx++;
            }
        }
    };
    void LoaderGltf::extractCameras(cgltf_data* data, Scene& scene) {
        for (cgltf_size i = 0; i < data->cameras_count; ++i) {
            cgltf_camera& cam = data->cameras[i];
            Camera camera;
            if (cam.type == cgltf_camera_type_perspective) {
                camera.type = Camera::Type::Perspective;
                camera.fovY = cam.data.perspective.yfov;
                camera.aspect = cam.data.perspective.aspect_ratio;
                camera.nearZ = cam.data.perspective.znear;
                camera.farZ = cam.data.perspective.zfar;
            }
            else {
                camera.type = Camera::Type::Orthographic;
                camera.orthoWidth = cam.data.orthographic.xmag;
                camera.orthoHeight = cam.data.orthographic.ymag;
                camera.nearZ = cam.data.orthographic.znear;
                camera.farZ = cam.data.orthographic.zfar;
            }
            scene.cameras.push_back(std::move(camera));
        }
    };
    void LoaderGltf::buildNodeTree(cgltf_data* data, Scene& scene) {
        // 建立映射，方便节点查找网格和相机
        std::unordered_map<cgltf_mesh*, int> meshMap;
        for (cgltf_size i = 0; i < data->meshes_count; ++i) {
            meshMap[&data->meshes[i]] = static_cast<int>(i);
        }
        std::unordered_map<cgltf_camera*, int> cameraMap;
        for (cgltf_size i = 0; i < data->cameras_count; ++i) {
            cameraMap[&data->cameras[i]] = static_cast<int>(i);
        }

        // 使用默认场景（通常索引0）
        cgltf_scene& defaultScene = data->scenes[data->scene ? data->scene - data->scenes : 0];
        for (cgltf_size i = 0; i < defaultScene.nodes_count; ++i) {
            processNode(defaultScene.nodes[i], nullptr, scene, meshMap, cameraMap);
        }
    };
    void LoaderGltf::processNode(cgltf_node* gltfNode, Node* parent, Scene& scene,
        const std::unordered_map<cgltf_mesh*, int>& meshMap,
        const std::unordered_map<cgltf_camera*, int>& cameraMap) {
        Node* node = scene.createNode(gltfNode->name ? gltfNode->name : "Unnamed", parent);

        // 设置变换矩阵
        if (gltfNode->has_matrix) {
            node->localTransform = glm::make_mat4(gltfNode->matrix);
        }
        else {
            glm::mat4 T = glm::mat4(1.0f);
            if (gltfNode->has_translation)
                T = glm::translate(T, glm::make_vec3(gltfNode->translation));
            if (gltfNode->has_rotation) {
                glm::quat rot = glm::make_quat(gltfNode->rotation);
                T *= glm::mat4_cast(rot);
            }
            if (gltfNode->has_scale)
                T = glm::scale(T, glm::make_vec3(gltfNode->scale));
            node->localTransform = T;
        }

        // 网格组件索引
        if (gltfNode->mesh) {
            auto it = meshMap.find(gltfNode->mesh);
            if (it != meshMap.end())
                node->meshIndex = it->second;
        }

        // 相机组件索引
        if (gltfNode->camera) {
            auto it = cameraMap.find(gltfNode->camera);
            if (it != cameraMap.end())
                node->cameraIndex = it->second;
        }

        // 递归子节点
        for (cgltf_size i = 0; i < gltfNode->children_count; ++i) {
            processNode( gltfNode->children[i], node, scene, meshMap, cameraMap);
        }
    };
}