#include "Atlas/Platform/Vulkan/VulkanRendererAPI.h"

namespace Atlas
{
	//void OpenGLMessageCallback(
	//	unsigned source,
	//	unsigned type,
	//	unsigned id,
	//	unsigned severity,
	//	int length,
	//	const char* message,
	//	const void* userParam)
	//{
	//	switch (severity)
	//	{
	//	case GL_DEBUG_SEVERITY_HIGH:         ATLAS_CORE_CRITICAL(message); return;
	//	case GL_DEBUG_SEVERITY_MEDIUM:       ATLAS_CORE_ERROR(message); return;
	//	case GL_DEBUG_SEVERITY_LOW:          ATLAS_CORE_WARN(message); return;
	//	case GL_DEBUG_SEVERITY_NOTIFICATION: ATLAS_CORE_TRACE(message); return;
	//	}
	//	ATLAS_CORE_ASSERT(false, "Unknown severity level!");
	//}

	void VulkanRendererAPI::Init()
	{

	}

	void VulkanRendererAPI::SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
	{
	}
}