#include <string>
#include <unordered_map>

#include <ship/Context.h>
#include <ship/resource/ResourceManager.h>
#include <ship/resource/archive/Archive.h>
#include <ship/resource/archive/ArchiveManager.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "z64.h"
}

// Sound fonts point at the sample a mod loaded over the base game's, so swapping that sample's contents changes the
// voice everywhere
struct VoiceSampleSwap {
    std::shared_ptr<Ship::IResource> mod;
    std::shared_ptr<Ship::IResource> original;
    SoundFontSample modSample;
};

static std::unordered_map<std::string, VoiceSampleSwap> sVoiceSamples;
static bool sVoiceSamplesFound = false;

static bool PlayerFormVoice_IsModArchive(const std::shared_ptr<Ship::Archive>& archive) {
    if (archive == nullptr) {
        return false;
    }
    const auto& archivePath = archive->GetPath();
    return archivePath.find("\\mods\\") != std::string::npos || archivePath.find("/mods/") != std::string::npos;
}

static std::shared_ptr<Ship::IResource> PlayerFormVoice_LoadOriginalSample(const std::string& path) {
    auto resourceManager = Ship::Context::GetRawInstance()->GetResourceManager();
    auto archives = resourceManager->GetArchiveManager()->GetArchives();
    for (const auto& archive : *archives) {
        if (PlayerFormVoice_IsModArchive(archive)) {
            continue;
        }
        if (archive->HasFile(path)) {
            return resourceManager->GetResourceLoader()->LoadResource(path, archive->LoadFile(path));
        }
    }
    return nullptr;
}

static void PlayerFormVoice_FindSamples() {
    sVoiceSamplesFound = true;

    auto resourceManager = Ship::Context::GetRawInstance()->GetResourceManager();
    auto archiveManager = resourceManager->GetArchiveManager();
    auto paths = archiveManager->ListFiles({ "audio/samples/Adult Link - *", "audio/samples/Child Link - *" }, {});

    for (const auto& path : *paths) {
        if (!PlayerFormVoice_IsModArchive(archiveManager->GetArchiveFromFile(path))) {
            continue;
        }

        auto mod = resourceManager->LoadResource(path);
        auto original = PlayerFormVoice_LoadOriginalSample(path);
        if (mod == nullptr || original == nullptr) {
            continue;
        }

        sVoiceSamples.emplace(path, VoiceSampleSwap{ mod, original, *(SoundFontSample*)mod->GetRawPointer() });
    }
}

static void PlayerFormVoice_Apply(int16_t sceneNum) {
    if (!sVoiceSamplesFound) {
        PlayerFormVoice_FindSamples();
    }

    bool useOriginal = ResourceMgr_IsPlayerForm(PLAYER_FORM_LINK);
    for (auto& [path, swap] : sVoiceSamples) {
        *(SoundFontSample*)swap.mod->GetRawPointer() =
            useOriginal ? *(SoundFontSample*)swap.original->GetRawPointer() : swap.modSample;
    }
}

static void RegisterPlayerFormVoice() {
    COND_HOOK(OnSceneInit, true, PlayerFormVoice_Apply);
}

static RegisterShipInitFunc initFunc(RegisterPlayerFormVoice);
