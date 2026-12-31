// Copyright (c) 2026 m0onquo
// SPDX-License-Identifier: GPL-3.0-only

#include "memory.h"
#include "offsets.h"
#include "chams.h"

void p(int code) { system("pause"); exit(code); }

int main()
{
    if (!mem->attach("RobloxPlayerBeta.exe"))
    {
        printf("Failed to attach to roblox\n");
        p(0x1);
    }
    mem->set_backend(backend_t::syscall_direct);


    auto v = getVisualEngine(true);

    auto entries = getEntities(v);
    auto shaders = getShaders(v);
    
    auto self = getEntity(v, "sigma"); // ur name
    printf("self: %s\n", RBX::getName(    RBX::getParent(self.humanoid)).c_str()  );

    printShaders(v, false);
    // return 67;

    for (auto entry : entries) {
        if (entry.humanoid == self.humanoid) { continue; }

        printf("%s swapped\n", RBX::getName(    RBX::getParent(entry.humanoid)).c_str()     );
        setDrawOnTop(entry, true);
        swapMaterial(shaders, entry.entities, "Plastic");
    }

}