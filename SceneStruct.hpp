#pragma once
#include<glm\glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include<string>
#include<memory>
#include<volk.h>
#include"vkBuffer.hpp"
namespace doro {
    struct Vertex {
        glm::vec3 position{};
        glm::vec3 normal{};
        glm::vec2 texCoord{};

        static VkVertexInputBindingDescription getBindingDescription() {
            VkVertexInputBindingDescription bindingDescription{};
            bindingDescription.binding = 0;
            bindingDescription.stride = sizeof(Vertex);
            bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
            return bindingDescription;
        }

        static std::array<VkVertexInputAttributeDescription, 3> getAttributeDescriptions() {
            std::array<VkVertexInputAttributeDescription, 3> attributeDescriptions{};

            attributeDescriptions[0].binding = 0;
            attributeDescriptions[0].location = 0;
            attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
            attributeDescriptions[0].offset = offsetof(Vertex, position);

            attributeDescriptions[1].binding = 0;
            attributeDescriptions[1].location = 1;
            attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
            attributeDescriptions[1].offset = offsetof(Vertex, normal);

            attributeDescriptions[2].binding = 0;
            attributeDescriptions[2].location = 2;
            attributeDescriptions[2].format = VK_FORMAT_R32G32_SFLOAT;
            attributeDescriptions[2].offset = offsetof(Vertex, texCoord);


            return attributeDescriptions;
        }
        bool operator==(const Vertex& other) const {
            return position == other.position && normal == other.normal && texCoord == other.texCoord;
        }
    };
    struct MeshData {
        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;
        int materialIndex = -1;  // 指向 Scene::materials 的索引(指向材质)
    };
    struct Material
    {
        std::string name;

        glm::vec4 baseColorFactor = glm::vec4(0.5f);    //基础色因子，定义反射色
        float metallicFactor = 0.0f;                    //金属度因子，定义材质的金属性
        float roughnessFactor = 0.5f;                   //粗糙度因子，定义材质表面粗糙程度

        std::string baseColorTexture;                   //基础色纹理贴图
        std::string normalTexture;                      //法线贴图
        std::string metallicRoughnessTexture;           //金属、粗糙度贴图
        std::string aoTexture;                          //ao反照率贴图
        std::string emissiveTexture;                    //自发光纹理
    };
    struct Camera {
        //枚举类型: 透视、正交
        enum class Type { Perspective, Orthographic } type = Type::Perspective;
        // 透视参数
        float fovY = glm::radians(45.0f);       //视角宽窄，值越大，看到范围越广，透视变形越强
        float aspect = 1.0f;                    //宽高比
        // 正交参数
        float orthoWidth = 10.0f;
        float orthoHeight = 10.0f;
        // 视口裁剪
        float nearZ = 0.1f;                     //近裁剪距离
        float farZ = 20.0f;                    //远裁剪距离
        // 位置与朝向
        glm::vec3 position = glm::vec3(0.0f, -5.0f, 0.0f); 
        glm::vec3 target = glm::vec3(0.0f, 0.0f, 0.0f);
        glm::vec3 up = glm::vec3(0.0f, 0.0f, 1.0f);  // 上方向改为 +Z

        //获取视图矩阵
        glm::mat4 getViewMatrix() const {
            return glm::lookAt(position, target, up);
        }
        //获取投影矩阵
        glm::mat4 getProjectionMatrix() const {
            if (type == Type::Perspective) {
                return glm::perspective(fovY, aspect, farZ, nearZ);
            }
            else {
                float halfW = orthoWidth * 0.5f;
                float halfH = orthoHeight * 0.5f;
                return glm::ortho(-halfW, halfW, -halfH, halfH, nearZ, farZ);
            }
        }
    };
    struct Light {
        //枚举类型: 平行光,点光源,聚光灯
        enum class Type { Directional, Point, Spot } type = Type::Directional;
        
        glm::vec3 color = glm::vec3(1.0f);      //光谱颜色
        float intensity = 1.0f;                 //发光强度
        // 点光源/聚光灯参数
        float range = 10.0f;                    //有效范围
        float spotAngle = glm::radians(45.0f);  //聚光角度(仅聚光灯)
    };
    struct Node {
        std::string name;
        glm::mat4 localTransform = glm::mat4(1.0f); // 相对于父节点的变换
        std::vector<std::unique_ptr<Node>> children;
        Node* parent = nullptr;

        // 组件索引
        int meshIndex = -1;   // 指向 Scene::meshes
        int cameraIndex = -1;   // 指向 Scene::cameras
        int lightIndex = -1;   // 指向 Scene::lights

        // 递归计算世界矩阵
        glm::mat4 getWorldMatrix() const {
            glm::mat4 world = localTransform;
            Node const* p = parent;
            while (p) {
                world = p->localTransform * world;
                p = p->parent;
            }
            return world;
        }
    };

    //GPU网格信息
    struct GPUMesh {
        std::unique_ptr<vkBuffer> vertexBuffer;
        std::unique_ptr<vkBuffer> indexBuffer;
        uint32_t vertexCount = 0;                 // 顶点数量
        uint32_t indexCount = 0;                  // 索引数量
        int materialIndex = -1;                   // 材质索引（指向材质数组）
    };

    //单个网格底层加速结构 
    struct BlasEntry {
        VkAccelerationStructureKHR as = VK_NULL_HANDLE;
        std::unique_ptr<vkBuffer> asBuffer{};
        VkDeviceAddress deviceAddress = 0;
        int materialIndex = -1;
    };
    //顶层加速结构
    struct TlasEntry {
        VkAccelerationStructureKHR as = VK_NULL_HANDLE;
        std::unique_ptr<vkBuffer> buffer;   // 持有 TLAS 存储
        VkDeviceAddress deviceAddress = 0;
    };
    //材质结构体
    struct alignas(16) GpuMaterial {
        float baseColorR, baseColorG, baseColorB, baseColorA; // 16 字节
        float metallicFactor;  // 4 字节
        float roughnessFactor; // 4 字节
        float padding1;        // 4 字节
        float padding2;        // 4 字节
    };
}