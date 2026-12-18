#pragma once

#include "Atlas/src/Core/PlatformDetection.h"

#ifdef ATLAS_PLATFORM_WINDOWS
	#ifndef NOMINMAX
		// See github.com/skypjack/entt/wiki/Frequently-Asked-Questions#warning-c4003-the-min-the-max-and-the-macro
		#define NOMINMAX
	#endif
#endif

#include <iostream>
#include <memory>
#include <utility>
#include <algorithm>
#include <functional>

#include <string>
#include <sstream>
#include <array>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <fstream>
#include <tuple>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <stdexcept>
#include <random>
#include <initializer_list>
#include <variant>
#include <cstdint>

#include "Atlas/src/Core/Base.h"

#include "Atlas/src/Core/Log.h"

#ifdef ATLAS_PLATFORM_WINDOWS
	#include <Windows.h>
#endif