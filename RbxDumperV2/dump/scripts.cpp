#include "../globals.h"
#include "../classes/helper.h"
#include "../classes/roblox.h"
#include "../lib/mem.hpp"
#include "dump.h"

#include <array>
#include <cstdint>
#include <exception>
#include <string>

namespace {
	bool isProtectedStringBytecode(uintptr_t embedded, uintptr_t ptrOff, uintptr_t sizeOff) {
		if (!Mem::IsValid(embedded))
			return false;

		const uintptr_t ptr = Mem::Read<uintptr_t>(embedded + ptrOff);
		const uintptr_t size = Mem::Read<uintptr_t>(embedded + sizeOff);
		if (!Mem::IsValid(ptr) || size < 12 || size > 65536)
			return false;

		const auto bytes = Mem::ReadBytesSafe(ptr, 12);
		if (bytes.size() < 12)
			return false;

		const uint8_t key[4] = {
			static_cast<uint8_t>(bytes[0] ^ 'R'),
			static_cast<uint8_t>((bytes[1] ^ 'S') - 41),
			static_cast<uint8_t>((bytes[2] ^ 'B') - 82),
			static_cast<uint8_t>((bytes[3] ^ '1') - 123),
		};

		constexpr uint8_t zstdMagic[4] = { 0x28, 0xB5, 0x2F, 0xFD };
		for (int i = 0; i < 4; ++i) {
			const uint8_t decoded = bytes[8 + i] ^ static_cast<uint8_t>(key[(8 + i) % 4] + (8 + i) * 41);
			if (decoded != zstdMagic[i])
				return false;
		}
		return true;
	}

	uintptr_t findBytecodeOffset(uintptr_t scriptInst, uintptr_t& ptrOff, uintptr_t& sizeOff, bool detectLayout) {
		if (!Mem::IsValid(scriptInst))
			return 0;

		static constexpr std::array<std::pair<uintptr_t, uintptr_t>, 6> layouts = {{
			{ 0x18, 0x28 },
			{ 0x10, 0x20 },
			{ 0x10, 0x18 },
			{ 0x18, 0x20 },
			{ 0x20, 0x28 },
			{ 0x20, 0x30 },
		}};

		for (int i = 0x100; i < 0x1000; i += 0x8) {
			try {
				const uintptr_t embedded = Mem::Read<uintptr_t>(scriptInst + i);
				if (!Mem::IsValid(embedded))
					continue;

				if (detectLayout) {
					for (const auto& [pOff, sOff] : layouts) {
						if (isProtectedStringBytecode(embedded, pOff, sOff)) {
							ptrOff = pOff;
							sizeOff = sOff;
							return i;
						}
					}
				} else if (isProtectedStringBytecode(embedded, ptrOff, sizeOff)) {
					return i;
				}
			}
			catch (const exception&) {}
		}
		return 0;
	}
}

void Dump::Scripts() {
	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");
	uintptr_t localScript = Roblox::FindFirstChild(workspace, "LocalScript");

	uintptr_t bytecodeSize = 0x28;
	uintptr_t bytecodePointer = 0x18;

	string lsGuid = "{704E7537-4EFC-4E9E-BB5A-60CDCA238EAD}";
	string lsHash = "d41d8cd98f00b204e9800998ecf8427e";

	Helper::DoBasicScan(BasicScanConfig<string>(
		"GUID",
		"LocalScript",
		{ localScript },
		{ lsGuid }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"Hash",
		"LocalScript",
		{ localScript },
		{ lsHash }
	));

	const uintptr_t localScriptBytecodeOffset = findBytecodeOffset(localScript, bytecodePointer, bytecodeSize, true);

	Globals::offsets.add("ByteCode", "LocalScript", localScriptBytecodeOffset, "unsigned __int64");

	Globals::offsets.add("Size", "ByteCode", bytecodeSize, "unsigned __int64");
	Globals::offsets.add("Pointer", "ByteCode", bytecodePointer, "unsigned __int64");

	uintptr_t moduleScript = Roblox::FindFirstChild(workspace, "ModuleScript");
	string msGuid = "{4330BBB6-38D5-43C8-B302-C2DC97068AF6}";

	Helper::DoBasicScan(BasicScanConfig<string>(
		"GUID",
		"ModuleScript",
		{ moduleScript },
		{ msGuid }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"Hash",
		"ModuleScript",
		{ moduleScript },
		{ lsHash }
	));

	const uintptr_t moduleScriptBytecodeOffset = findBytecodeOffset(moduleScript, bytecodePointer, bytecodeSize, false);
	Globals::offsets.add("ByteCode", "ModuleScript", moduleScriptBytecodeOffset, "unsigned __int64");

	uintptr_t script = Roblox::FindFirstChild(workspace, "Script");
	string scriptGuid = "{7C692C7B-5ABE-400F-AA26-035C6BC2A36A}";

	Helper::DoBasicScan(BasicScanConfig<string>(
		"GUID",
		"Script",
		{ script },
		{ scriptGuid }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"Hash",
		"Script",
		{ script },
		{ lsHash }
	));

	const uintptr_t scriptBytecodeOffset = findBytecodeOffset(script, bytecodePointer, bytecodeSize, false);
	Globals::offsets.add("ByteCode", "Script", scriptBytecodeOffset, "unsigned __int64");
}
