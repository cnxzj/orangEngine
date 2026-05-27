E:
cd E:\c++\orangEngine\spv
E:/vulkan/vk/Bin/glslc.exe  depth/depthVert.vs -o depth/depthVert.vs.spv
E:/vulkan/vk/Bin/glslc.exe  depth/depthFrag.frag -o depth/depthFrag.frag.spv

E:/vulkan/vk/Bin/glslc.exe  gBuffer/gbufferVert.vs -o gBuffer/gbufferVert.vs.spv
E:/vulkan/vk/Bin/glslc.exe  gBuffer/gbufferFrag.frag -o gBuffer/gbufferFrag.frag.spv

E:/vulkan/vk/Bin/glslc.exe  light/lightVert.vs -o light/lightVert.vs.spv
E:/vulkan/vk/Bin/glslc.exe  light/lightFrag.frag -o light/lightFrag.frag.spv

E:/vulkan/vk/Bin/glslc.exe  --target-spv=spv1.4 --target-env=vulkan1.4  rayTracing/raygen.rgen -o rayTracing/raygen.rgen.spv
E:/vulkan/vk/Bin/glslc.exe  --target-spv=spv1.4 --target-env=vulkan1.4  rayTracing/closesthit.rchit -o rayTracing/closesthit.rchit.spv
E:/vulkan/vk/Bin/glslc.exe  --target-spv=spv1.4 --target-env=vulkan1.4  rayTracing/miss.rmiss -o rayTracing/miss.rmiss.spv

E:/vulkan/vk/Bin/glslc.exe  composite/compositeVert.vs -o composite/compositeVert.vs.spv
E:/vulkan/vk/Bin/glslc.exe  composite/compositeFrag.frag -o composite/compositeFrag.frag.spv
pause;