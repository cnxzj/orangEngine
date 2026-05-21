#pragma once
#include"IRenderPass.hpp"

namespace doro {
	class RayTracingPass : public IRenderPass
	{
	public:
		RayTracingPass() = default;
		~RayTracingPass();

		void init();

		void resize();

		void record() const;

		void clean();
	private:

	};
}

