#pragma once

#include <memory>

#include "Atlas/src/Core/PlatformDetection.h"

#ifdef ATLAS_DEBUG
	#if defined(ATLAS_PLATFORM_WINDOWS)
		#define ATLAS_DEBUGBREAK() __debugbreak()
	#elif defined(ATLAS_PLATFORM_LINUX)
		#include <signal.h>
		#define ATLAS_DEBUGBREAK() raise(SIGTRAP)
	#else
		#error "Platform doesn't support debugbreak yet!"
	#endif
	#define ATLAS_ENABLE_ASSERTS
#else
	#define ATLAS_DEBUGBREAK()
#endif

#define ATLAS_EXPAND_MACRO(x) x
#define ATLAS_STRINGIFY_MACRO(x) #x

#define BIT(x) (1 << x)

#define ATLAS_BIND_EVENT_FN(fn) [this](auto&&... args) -> decltype(auto) { return this->fn(std::forward<decltype(args)>(args)...); }

#include "Atlas/src/Core/Log.h"
#include "Atlas/src/Core/Assert.h"