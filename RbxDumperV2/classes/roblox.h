#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Roblox {
	std::vector<uintptr_t> GetChildren(uintptr_t instance);
	std::string GetName(uintptr_t instance);
	std::string GetClassN(uintptr_t instance);
	uintptr_t FindFirstChild(uintptr_t instance, std::string name);
}
