#pragma once
#include "../lib/mem.hpp"
#include "../lib/dissasemble.h"
#include "../lib/logger.h"
#include "../globals.h"
#include "offset.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <vector>

template<typename T>
class BasicScanConfig {
public:
	std::string name;
	std::string catagory;

	std::vector<uintptr_t> targetInstances;
	std::vector<T> expectedValues;

	uintptr_t start = 0x0;
	uintptr_t end = 0x1000;
	uintptr_t step = 0x1;

	bool doubleRead = false;
	float elipson = 0.001f;

	BasicScanConfig(std::string name, std::string catagory, std::vector<uintptr_t> targetInstances, std::vector<T> expectedValues, uintptr_t start = 0x0, uintptr_t end = 0x1000, uintptr_t step = 0x1, bool doubleRead = false, float elipson = 0.001f) {
		this->name = name;
		this->catagory = catagory;
		this->targetInstances = targetInstances;
		this->expectedValues = expectedValues;
		this->start = start;
		this->end = end;
		this->step = step;
		this->doubleRead = doubleRead;
		this->elipson = elipson;
	}
};

class RTTIScanConfig {
public:
	std::string name;
	std::string catagory;
	std::string type;

	std::vector<uintptr_t> targetInstances;
	std::vector<std::string> expectedValues;

	uintptr_t start = 0x0;
	uintptr_t end = 0x1000;
	uintptr_t step = 0x1;

	RTTIScanConfig(std::string name, std::string catagory, std::vector<uintptr_t> targetInstances, std::vector<std::string> expectedValues, std::string type = "unknown", uintptr_t start = 0x0, uintptr_t end = 0x1000, uintptr_t step = 0x1) {
		this->name = name;
		this->catagory = catagory;
		this->targetInstances = targetInstances;
		this->expectedValues = expectedValues;
		this->start = start;
		this->end = end;
		this->step = step;
		this->type = type;
	}
};

namespace Helper {
	inline std::string NormalizeTypeName(const std::string& input)
	{
		std::string result = input;

		if (result.rfind("struct ", 0) == 0)
			result.erase(0, 7);

		if (result.rfind("class ", 0) == 0)
			result.erase(0, 6);

		if (result.find("std::basic_string") != std::string::npos)
			result = "string";

		return result;
	}

	template<typename T>
	inline RbxDumper::Offset DoBasicScan(BasicScanConfig<T> config)
	{
		std::string typeString = NormalizeTypeName(typeid(T).name());

		if (config.step == 0 || config.targetInstances.empty() || config.targetInstances.size() != config.expectedValues.size()) {
			Logger::Log(Logger::Level::Warning, "Invalid scan config for " + config.catagory + "::" + config.name);

			RbxDumper::Offset offset(config.name, config.catagory, 0, typeString);
			Globals::offsets.add(offset);
			return offset;
		}

		for (uintptr_t i = config.start; i < config.end; i += config.step) {
			bool allMatch = true;

			for (size_t j = 0; j < config.targetInstances.size(); j++) {
				uintptr_t addressToCheck = config.targetInstances[j] + i;
				const T& expected = config.expectedValues[j];

				bool matches = false;

				if constexpr (std::is_same_v<T, std::string>) {
					if (config.doubleRead)
						addressToCheck = Mem::Read<uintptr_t>(addressToCheck);

					matches = Mem::ReadString(addressToCheck) == expected;
				}
				else {
					const T valueAtAddress = Mem::Read<T>(addressToCheck);

					if constexpr (std::is_floating_point_v<T>)
						matches = !std::isnan(valueAtAddress) && std::abs(valueAtAddress - expected) <= config.elipson;
					else if constexpr (std::is_same_v<T, Vector2>)
						matches = !std::isnan(valueAtAddress.x) && !std::isnan(valueAtAddress.y) &&
							std::abs(valueAtAddress.x - expected.x) <= config.elipson &&
							std::abs(valueAtAddress.y - expected.y) <= config.elipson;
					else if constexpr (std::is_same_v<T, Vector3>)
						matches = !std::isnan(valueAtAddress.x) && !std::isnan(valueAtAddress.y) && !std::isnan(valueAtAddress.z) &&
							std::abs(valueAtAddress.x - expected.x) <= config.elipson &&
							std::abs(valueAtAddress.y - expected.y) <= config.elipson &&
							std::abs(valueAtAddress.z - expected.z) <= config.elipson;
					else
						matches = valueAtAddress == expected;
				}

				if (!matches) {
					allMatch = false;
					break;
				}
			}

			if (allMatch) {
				RbxDumper::Offset offset(config.name, config.catagory, i, typeString);
				Globals::offsets.add(offset);
				return offset;
			}
		}

		Logger::Log(Logger::Level::Warning, "No offset found for " + config.catagory + "::" + config.name);

		RbxDumper::Offset offset(config.name, config.catagory, 0, typeString);
		Globals::offsets.add(offset);
		return offset;
	}

	RbxDumper::Offset DoRTTIScan(RTTIScanConfig config);
	
	std::vector<uintptr_t> ScanStringRuntime(const std::string& target, uintptr_t maxScanSize = 0x10000000);
	std::vector<uintptr_t> ScanXrefsRuntime(uintptr_t targetAddress, uintptr_t maxScanSize = 0x8000000);
	std::vector<Dissasembler::Instruction> DisassembleRuntime(uintptr_t address, size_t size, size_t bytesAbove = 0);
	std::vector<Dissasembler::Instruction> FindStringRuntime(const std::string& targetString, size_t bytesAbove = 100, size_t bytesTotal = 200);
}
