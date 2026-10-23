#include "Atlas/Renderer/RenderCommand.h"

namespace Atlas
{
	std::unique_ptr<RendererAPI> RenderCommand::s_RendererAPI = RendererAPI::Create();
}