#pragma once

#include "Atlas/Core/Base.h"

namespace Atlas
{
	class Event;

	class ImGuiLayer
	{
	public:
		virtual ~ImGuiLayer() = default;

		virtual void Begin() = 0;
		virtual void End() = 0;
		virtual void OnEvent(Event& event);

		void SetBlockEvents(bool blockEvents) { m_BlockEvents = blockEvents; }
		bool IsBlockingEvents() const { return m_BlockEvents; }

		static std::unique_ptr<ImGuiLayer> Create();

	protected:
		bool m_BlockEvents = true;
	};
}
