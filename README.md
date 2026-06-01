[README.md](https://github.com/user-attachments/files/28441726/README.md)
# ⚙️ OrangeEngine - 基于 Vulkan 的延迟混合渲染器


[>> 点击观看项目演示视频](https://b23.tv/eR5Yw0o) 

## 📖 项目简介

`OrangeEngine` 是我从零开始构建的现代实时渲染引擎，旨在深入学习和实践 Vulkan API、延迟渲染、PBR材质以及硬件光线追踪等技术。

本项目并非游戏引擎，而是一个专注于**渲染核心架构**的中间件。它展示了如何构建一个清晰、可扩展的渲染管线，能够高效地处理复杂的图形任务。

## ✨ 核心特性

*   **🖼️ 延迟渲染管线**：实现 `DepthPrePass`、`GBufferPass`、`LightingPass` 等多阶段渲染。
*   **💡 PBR 光照模型**：基于 Cook-Torrance BRDF，支持金属/粗糙度工作流。
*   **🌍 硬件光线追踪**：集成 `VK_KHR_ray_tracing`，实现间接漫反射光照，实现光栅化与光追的混合渲染。
*   **🎮 glTF 模型加载**：通过 `cgltf` 库加载和解析 glTF 2.0 标准模型。
*   **🛠️ 多帧同步管理**：实现了健壮的CPU-GPU同步机制，解决资源竞争，确保渲染流畅。
*   **🎨 后处理效果**：包括环境光遮蔽(AO)、MSAA抗锯齿等。

## 🛠️ 技术栈

*   **语言**: C++17
*   **图形API**: Vulkan 1.4
*   **数学库**: GLM
*   **窗口与输入**: SDL2
*   **模型加载**: cgltf
*   **纹理加载**: SDL_Image
*   **着色器编译**: glslc
*   **调试工具**: RenderDoc

## 🏗️ 架构设计

项目遵循严格的分层设计，确保高内聚、低耦合：

*   **App**: 应用层，负责窗口管理和主循环。
*   **Core**: 工具层，封装通用的工具函数和结构体。
*   **Renderer/Passes**: 渲染核心，定义各个独立的渲染阶段（如Depth, GBuffer, Lighting, RayTracing, Composite）。
*   **Renderer/Resources**: GPU资源封装，主要是Buffer, Image, Sampler, Shader。
*   **Renderer/ResourcesManager**: GPU资源管理器，管理摄像机，光线追踪所要使用的blas和tlas，以及模型中加载的顶点结构
*   **Renderer/Backend**: 封装 Vulkan 实例、设备和交换链等底层对象。
*   **Scene**: 场景图与纯数据模型，不依赖任何Vulkan代码。
*   **Loader**: 负责解析外部文件（如glTF）并填充Scene数据。
*   **外部资源文件**: shader文件夹中存放着色器文件，gltf中则存放渲染示例用到的损坏头盔模型

## 🚀 构建与运行

### 环境要求
*   Windows 10/11
*   Visual Studio 2022
*   SDL2
*   [Vulkan SDK 1.4.xxx](https://vulkan.lunarg.com/)
*   支持光线追踪的NVIDIA RTX或AMD RX 系列显卡

### 步骤
1.  克隆仓库到本地: `git clone https://github.com/你的用户名/OrangeEngine.git`
2.  使用 Visual Studio 打开根目录下的 `orangEngine.sln`。
3.  在项目属性中，确认已正确配置 Vulkan SDK 的包含目录和库目录。
4.  选择 `Debug` 或 `Release` 配置，生成并运行项目。
