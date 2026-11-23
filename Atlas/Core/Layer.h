#pragma once

#include "Atlas/Core/Base.h"
#include "Atlas/Core/Timestep.h"
#include "Atlas/Events/Event.h"

namespace Atlas
{
	class Layer
	{
	public:
		Layer(const std::string& name = "Layer");
		virtual ~Layer() = default;

		virtual void OnAttach     ()                  {}
		virtual void OnDetach     ()                  {}
		virtual void OnUpdate     (Timestep timestep) {}
		virtual void OnImGuiRender()                  {}
		virtual void OnEvent      (Event& event)      {}

		const std::string& GetName() const { return m_DebugName; }

	protected:
		std::string m_DebugName;
	};
}