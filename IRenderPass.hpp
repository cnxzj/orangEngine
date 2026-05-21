#pragma once
#include <vulkan\vulkan.hpp>
#include "vkCommand.hpp"
#include "myStruct.hpp"
#include "SceneStruct.hpp"
namespace doro {
	class IRenderPass {
	public:
		virtual ~IRenderPass() = default;

		virtual void init() {};

		virtual void resize() {};

		virtual void record() const {};

		virtual void clean() = 0;
	};
}