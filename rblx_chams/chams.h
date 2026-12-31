#pragma once

#include <array>

#include "rtti.h"
#include "offsets.h"

static uintptr_t getVisualEngine(bool print = false) {
    auto v = mem->read<uintptr_t>(mem->get_process_base() + RBX::VisualEngine::Pointer);
    if (print) // print the address if true
        printf("VisualEngine: 0x%llx\n", v);
    return v;
}

std::vector<RBX::HumanoidFastCluster> getEntities(uintptr_t visual_engine) {
    std::vector<RBX::HumanoidFastCluster> list;
    uintptr_t base = mem->get_process_base();

    uintptr_t scene_updater = mem->read<uintptr_t>(visual_engine + RBX::VisualEngine::SceneUpdater);
    if (!rtti::rtti_verify(scene_updater, "RBX::Graphics::SceneUpdater")) {
        printf("SceneUpdater Invalid\n");
        return list;
    }

    uintptr_t buckets = mem->read<uintptr_t>(scene_updater + RBX::SceneUpdater::EntityList);
    uint32_t  mask = mem->read<uint32_t>(scene_updater + RBX::SceneUpdater::EntityList + 0x10); // 0x578, not sure if this gonna change
    uint32_t  capacity = mask + 1;

    if (!IsValidAddr(buckets) || mask == 0 || capacity > 65536) {
        printf("EntityList Invalid (buckets: 0x%p, mask: %d, capacity: %d)\n", buckets, mask, capacity);
        // return list;
    }

    for (uint32_t idx = 0; idx < capacity; ++idx) {
        uintptr_t slot = buckets + (static_cast<uintptr_t>(idx) * RBX::SceneUpdater::Stride);
        uintptr_t humanoid = mem->read<uintptr_t>(slot);
        if (!IsValidAddr(humanoid) || !rtti::rtti_verify(humanoid, "RBX::Humanoid"))
            continue;

        uintptr_t cluster_list = mem->read<uintptr_t>(slot + 0x8);
        if (!IsValidAddr(cluster_list))
            continue;

        uintptr_t fast_cluster = mem->read<uintptr_t>(cluster_list + 0x0);
        if (!IsValidAddr(fast_cluster) || !rtti::rtti_verify(fast_cluster, "RBX::Graphics::FastCluster"))
            continue;

        uintptr_t ent_begin = mem->read<uintptr_t>(fast_cluster + RBX::FastCluster::EntityArray);
        uintptr_t ent_end = mem->read<uintptr_t>(fast_cluster + RBX::FastCluster::EntityArray + 0x8);
        if (!IsValidAddr(ent_begin) || !IsValidAddr(ent_end) || ent_end <= ent_begin || (ent_end - ent_begin) > 0x1000)
            continue;

        std::vector<uintptr_t> cluster_entities;
        for (uintptr_t p = ent_begin; p < ent_end; p += 0x8) {
            uintptr_t entity_ptr = mem->read<uintptr_t>(p);
            if (IsValidAddr(entity_ptr) && rtti::rtti_verify(entity_ptr, "RBX::Graphics::FastClusterEntity")) {
                cluster_entities.push_back(entity_ptr);
            }
        }

        if (!cluster_entities.empty()) {
            list.push_back({ humanoid, std::move(cluster_entities) });
        }
    }

    return list;
}

RBX::HumanoidFastCluster getEntity(uintptr_t visual_engine, std::string entity_name) {
    auto entities = getEntities(visual_engine);

    for (auto entity : entities) {
        auto name = RBX::getName(   RBX::getParent(entity.humanoid)    );
        if (name == entity_name) {
            return entity;
        }
    }
    return {};
}

std::vector<RBX::Shader> getShaders(uintptr_t visual_engine) {
    uintptr_t shader_manager = mem->read<uintptr_t>(visual_engine + RBX::VisualEngine::ShaderManager);
    if (!rtti::rtti_verify(shader_manager, "RBX::Graphics::ShaderManager")) {
        printf("ShaderManager Invalid\n");
        return {};
    }

    std::vector<RBX::Shader> shaders;

    uintptr_t list = mem->read<uintptr_t>(shader_manager + RBX::ShaderManager::Nodes);
    if (!IsValidAddr(list)) return {};

    uintptr_t node = mem->read<uintptr_t>(list + RBX::ShaderManager::NodeToNext);
    while (IsValidAddr(node) && node != list) {

        std::string name = ReadRobloxString(node + RBX::ShaderManager::NodeName);
        uintptr_t shader = mem->read<uintptr_t>(node + RBX::ShaderManager::Shader);
        uintptr_t ref = mem->read<uintptr_t>(node + RBX::ShaderManager::Shader + 0x8);

        shaders.emplace_back(shader, ref, name);

        node = mem->read<uintptr_t>(node + RBX::ShaderManager::NodeToNext);
    }

    return shaders;
}
RBX::Shader getShader(const std::vector<RBX::Shader>& shaders, const std::string& shader_name, bool exact_match = false) {
    for (const auto& shader : shaders) {
        bool match = exact_match ? (shader.name == shader_name) : (shader.name.find(shader_name) != std::string::npos);

        if (match) {
            return shader;
        }
    }
    return {};
}
std::string getShaderName(const std::vector<RBX::Shader>& shaders, uintptr_t shader_ptr) {
    for (const auto& shader : shaders) {
        if (shader.ptr == shader_ptr) {
            return shader.name;
        }
    }
    return "idk man";
}
void printShaders(uintptr_t visual_engine, bool DefaultUnifiedOnly) {
    auto shaders = getShaders(visual_engine);
    for (int i = 0; i < shaders.size(); i++) {
        auto name = getShaderName(shaders, shaders[i].ptr);
        if (DefaultUnifiedOnly and name.find("DefaultUnified") == std::string::npos) {
            continue;
        }

        printf("shaders[%d] %s\n", i, shaders[i].name.c_str());
    }
}



// main stuff
RBX::Shader getPixelShader(const std::vector<RBX::Shader>& shaders, const std::string& keyword, const std::string& suffix) {
    RBX::Shader fallback{};
    for (const auto& shader : shaders) {
        size_t comma = shader.name.find(',');
        if (comma == std::string::npos) continue;

        std::string fs_part = shader.name.substr(comma + 1); // everything after the comma
        if (fs_part.find(keyword) == std::string::npos) continue;

        if (!suffix.empty() && fs_part.find(suffix) != std::string::npos) {
            return shader;
        }
        if (!fallback.ptr) fallback = shader;
    }
    return fallback;
}
void swapMaterial(const std::vector<RBX::Shader>& shaders, const std::vector<uintptr_t>& entities, const std::string& name) {
    int p = false;

    for (uintptr_t entity : entities) {
        uintptr_t material = mem->read<uintptr_t>(entity + RBX::FastClusterEntity::Material);
        if (!material) continue;

        uintptr_t tech_begin = mem->read<uintptr_t>(material + RBX::FastClusterEntity::Material_Technique_Begin);
        uintptr_t tech_end = mem->read<uintptr_t>(material + RBX::FastClusterEntity::Material_Technique_End);

        for (uintptr_t tech = tech_begin; tech < tech_end; tech += RBX::FastClusterEntity::Material_Technique_Stride) {
            if (mem->read<int>(tech + RBX::FastClusterEntity::Material_Technique_PassID) != 0)
                continue;

            uintptr_t cur_prog = mem->read<uintptr_t>(tech + RBX::FastClusterEntity::Material_Technique_ShaderProgramD3D11);
            std::string cur_name = getShaderName(shaders, cur_prog);

            std::string fs_suffix;
            size_t comma = cur_name.find(',');
            if (comma != std::string::npos) {
                size_t fs_pos = cur_name.find("FS", comma);
                if (fs_pos != std::string::npos && fs_pos + 10 <= cur_name.size()) {
                    fs_suffix = cur_name.substr(fs_pos + 2, 8);
                }
            }

            auto target = getPixelShader(shaders, name, fs_suffix);
            if (!target.ptr) continue;

            if (!p) {
                p = true;
                printf("using shader %s\n", target.name.c_str());
            }

            uintptr_t new_ps = mem->read<uintptr_t>(target.ptr + RBX::FastClusterEntity::PixelShader);
            uintptr_t new_ps_ref = mem->read<uintptr_t>(target.ptr + RBX::FastClusterEntity::PixelShader + 0x8);

            mem->write<uintptr_t>(cur_prog + RBX::FastClusterEntity::PixelShader, new_ps);
            mem->write<uintptr_t>(cur_prog + RBX::FastClusterEntity::PixelShader + 0x8, new_ps_ref); // control block
        }
    }
}
void setDrawOnTop(RBX::HumanoidFastCluster entity, bool state) {
    for (auto FCE : entity.entities) {
        mem->write<uint16_t>(FCE + RBX::FastClusterEntity::RenderID, RBX::RenderID::AlwaysOnTop);
    }
}