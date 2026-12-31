#pragma once
#include <cstdint>
#include <memory>

inline bool IsValidAddr(uintptr_t addr) {
	return addr > 0x10000 and addr < 0x00007FFFFFFFFFFF;
}

namespace RBX {

	inline constexpr uintptr_t Parent = 0x60;
	inline uintptr_t getParent(uintptr_t instance) {
		return mem->read<uintptr_t>(instance + Parent);
	}

	inline constexpr uintptr_t Name = 0x68;
	inline std::string getName(uintptr_t instance) {
		return ReadRobloxString(instance + Name);
	}

	namespace VisualEngine {
		inline constexpr uint64_t Pointer = 0x8e898f8;
		inline constexpr uint64_t ShaderManager = 0xBB8; // RBX::Graphics::ShaderManager
		inline constexpr uint64_t SceneUpdater = 0xB40; // RBX::Graphics::SceneUpdater
	}
	namespace SceneUpdater {
		inline constexpr uintptr_t EntityList = 0x568;
		inline constexpr uintptr_t Stride = 0x20; // not an offset, just a constant value
	}

	namespace ShaderManager {
		inline constexpr uintptr_t  Nodes = 0x80;
		inline constexpr uintptr_t  NodeToNext = 0x0;
		inline constexpr uintptr_t  NodeName = 0x10; // sso string
		inline constexpr uintptr_t  Shader = 0x30; // RBX::Graphics::ShaderProgramD3D11
	}

	namespace FastCluster {
		inline constexpr uintptr_t EntityArray = 0x48;
	}
	namespace FastClusterEntity {
		inline constexpr uintptr_t RenderID = 0x10;
		inline constexpr uintptr_t Material_Technique_PassID = 0x4;
		inline constexpr uintptr_t Material = 0x70;
		inline constexpr uintptr_t Material_Technique_Begin = 0x0;
		inline constexpr uintptr_t Material_Technique_End = 0x8;
		inline constexpr uintptr_t Material_Technique_Capacity = 0x10;
		inline constexpr uintptr_t Material_Technique_ShaderProgramD3D11 = 0x28;
		inline constexpr uintptr_t Material_Technique_Stride = 0x88;

		inline constexpr uintptr_t PixelShader = 0x50;
	}

	enum RenderID {
		AlwaysOnTop = 13,
		Bloom = 5
	};

	struct Shader {
		uintptr_t ptr;
		uintptr_t ref;
		std::string name;
	};

	struct HumanoidFastCluster {
		uintptr_t humanoid;
		std::vector<uintptr_t> entities;
	};
}