#include "Dumper.hpp"
#include "core/engine/Engine.hpp"
#include "updater/http/HttpHelper.hpp"

bool Dumper::Init() {
    return GetInstance().InitImpl();
}

bool Dumper::InitImpl() {
    auto client = Engine::GetClient();
    auto engine = Engine::GetEngine();

    if (!client.base || !engine.base) {
        LOGF(FATAL, "Module bases are not set, cannot dump offsets");
        return false;
    }

    bool online_success = false;

    LOGF(INFO, "Attempting to fetch latest CS2 offsets online...");
    json offsets_json;
    json client_dll_json;

    int r1 = HttpHelper::Get("https://raw.githubusercontent.com/a2x/cs2-dumper/main/output/offsets.json", offsets_json);
    int r2 = HttpHelper::Get("https://raw.githubusercontent.com/a2x/cs2-dumper/main/output/client_dll.json", client_dll_json);

    json buttons_json;
    int r3 = HttpHelper::Get("https://raw.githubusercontent.com/a2x/cs2-dumper/main/output/buttons.json", buttons_json);

    if (r1 == 200 && r2 == 200) {
        try {
            // Parse global offsets
            auto& client_offsets = offsets_json["client.dll"];
            offsets::entityList = client_offsets.value("dwEntityList", 0);
            offsets::viewMatrix = client_offsets.value("dwViewMatrix", 0);
            offsets::viewAngles = client_offsets.value("dwViewAngles", 0);
            offsets::localPlayerController = client_offsets.value("dwLocalPlayerController", 0);
            offsets::localPlayerPawn = client_offsets.value("dwLocalPlayerPawn", 0);
            offsets::globalVars = client_offsets.value("dwGlobalVars", 0);
            offsets::plantedC4 = client_offsets.value("dwPlantedC4", 0);

            // Button offsets (from buttons.json)
            if (r3 == 200 && buttons_json.contains("client.dll")) {
                offsets::attack = buttons_json["client.dll"].value("attack", 0);
                offsets::jump = buttons_json["client.dll"].value("jump", 0);
            }

            auto& engine_offsets = offsets_json["engine2.dll"];
            offsets::buildNumber = engine_offsets.value("dwBuildNumber", 0);

            // Parse client classes
            auto& classes = client_dll_json["client.dll"]["classes"];

            // controller
            offsets::controller::m_hPawn = classes["CBasePlayerController"]["fields"].value("m_hPawn", 0);
            offsets::controller::m_steamID = classes["CBasePlayerController"]["fields"].value("m_steamID", 0);
            offsets::controller::m_iszPlayerName = classes["CBasePlayerController"]["fields"].value("m_iszPlayerName", 0);
            offsets::controller::m_bIsLocalPlayerController = classes["CBasePlayerController"]["fields"].value("m_bIsLocalPlayerController", 0);
            offsets::controller::m_pInGameMoneyServices = classes["CCSPlayerController"]["fields"].value("m_pInGameMoneyServices", 0);
            offsets::controller::m_iAccount = classes["CCSPlayerController_InGameMoneyServices"]["fields"].value("m_iAccount", 0);
            offsets::controller::m_iPing = classes["CCSPlayerController"]["fields"].value("m_iPing", 0);

            // pawn
            offsets::pawn::m_vOldOrigin = classes["C_BasePlayerPawn"]["fields"].value("m_vOldOrigin", 0);
            offsets::pawn::m_iHealth = classes["C_BaseEntity"]["fields"].value("m_iHealth", 0);
            offsets::pawn::m_iTeamNum = classes["C_BaseEntity"]["fields"].value("m_iTeamNum", 0);
            offsets::pawn::m_bIsScoped = classes["C_CSPlayerPawn"]["fields"].value("m_bIsScoped", 0);
            offsets::pawn::m_ArmorValue = classes["C_CSPlayerPawn"]["fields"].value("m_ArmorValue", 0);
            offsets::pawn::m_bIsDefusing = classes["C_CSPlayerPawn"]["fields"].value("m_bIsDefusing", 0);
            offsets::pawn::m_iIDEntIndex = classes["C_CSPlayerPawn"]["fields"].value("m_iIDEntIndex", 0);
            offsets::pawn::m_vecAbsVelocity = classes["C_BaseEntity"]["fields"].value("m_vecAbsVelocity", 0);
            offsets::pawn::m_fFlags = classes["C_BaseEntity"]["fields"].value("m_fFlags", 0x3F0);
            offsets::pawn::m_pGameSceneNode = classes["C_BaseEntity"]["fields"].value("m_pGameSceneNode", 0);
            offsets::pawn::m_entitySpottedState = classes["C_CSPlayerPawn"]["fields"].value("m_entitySpottedState", 0);
            offsets::pawn::m_bSpottedByMask = classes["EntitySpottedState_t"]["fields"].value("m_bSpottedByMask", 0);
            offsets::pawn::m_flFlashOverlayAlpha = classes["C_CSPlayerPawnBase"]["fields"].value("m_flFlashOverlayAlpha", 0);
            offsets::pawn::m_flFlashMaxAlpha = classes["C_CSPlayerPawnBase"]["fields"].value("m_flFlashMaxAlpha", 5388);
            offsets::pawn::m_flFlashDuration = classes["C_CSPlayerPawnBase"]["fields"].value("m_flFlashDuration", 5392);
            offsets::pawn::m_pWeaponServices = classes["C_BasePlayerPawn"]["fields"].value("m_pWeaponServices", 0);
            offsets::pawn::m_hActiveWeapon = classes["CPlayer_WeaponServices"]["fields"].value("m_hActiveWeapon", 0);
            offsets::pawn::m_AttributeManager = classes["C_EconEntity"]["fields"].value("m_AttributeManager", 0);
            offsets::pawn::m_Item = classes["C_AttributeContainer"]["fields"].value("m_Item", 0);
            offsets::pawn::m_iItemDefinitionIndex = classes["C_EconItemView"]["fields"].value("m_iItemDefinitionIndex", 0);
            offsets::pawn::m_iClip1 = classes["C_BasePlayerWeapon"]["fields"].value("m_iClip1", 0);
            offsets::pawn::m_bInReload = classes["C_CSWeaponBase"]["fields"].value("m_bInReload", 0);
            offsets::pawn::m_pObserverServices = classes["C_BasePlayerPawn"]["fields"].value("m_pObserverServices", 0);
            offsets::pawn::m_Glow = classes["C_BaseModelEntity"]["fields"].value("m_Glow", 0);
            if (classes["C_BaseModelEntity"]["fields"].contains("m_clrRender"))
                offsets::pawn::m_clrRender = classes["C_BaseModelEntity"]["fields"].value("m_clrRender", 0);
            if (classes.contains("C_BasePlayerPawn") && classes["C_BasePlayerPawn"].contains("fields")) {
                auto& bpf = classes["C_BasePlayerPawn"]["fields"];
                if (bpf.contains("m_pCameraServices"))
                    offsets::pawn::m_pCameraServices = bpf.value("m_pCameraServices", 0);
            }
            if (classes.contains("CBasePlayerController") && classes["CBasePlayerController"].contains("fields")) {
                auto& cf = classes["CBasePlayerController"]["fields"];
                if (cf.contains("m_iDesiredFOV"))
                    offsets::controller::m_iDesiredFOV = cf.value("m_iDesiredFOV", 0x6F0);
            }
            if (classes.contains("CPlayer_CameraServices") && classes["CPlayer_CameraServices"].contains("fields")) {
                auto& csf = classes["CPlayer_CameraServices"]["fields"];
                if (csf.contains("m_iFOV"))
                    offsets::cameraServices::m_iFOV = csf.value("m_iFOV", 0);
            }

            // smoke
            offsets::smoke::m_nSmokeEffectTickBegin = classes["C_SmokeGrenadeProjectile"]["fields"].value("m_nSmokeEffectTickBegin", 4960);
            offsets::smoke::m_bDidSmokeEffect = classes["C_SmokeGrenadeProjectile"]["fields"].value("m_bDidSmokeEffect", 4964);
            offsets::smoke::m_nVoxelFrameDataSize = classes["C_SmokeGrenadeProjectile"]["fields"].value("m_nVoxelFrameDataSize", 5024);
            offsets::smoke::m_bSmokeVolumeDataReceived = classes["C_SmokeGrenadeProjectile"]["fields"].value("m_bSmokeVolumeDataReceived", 5033);
            offsets::smoke::m_bSmokeEffectSpawned = classes["C_SmokeGrenadeProjectile"]["fields"].value("m_bSmokeEffectSpawned", 5034);

            // sky
            offsets::sky::m_vTintColor = classes["C_EnvSky"]["fields"].value("m_vTintColor", 4268);
            offsets::sky::m_bEnabled = classes["C_EnvSky"]["fields"].value("m_bEnabled", 4300);

            // fog
            offsets::fog::m_TintColor = classes["C_EnvVolumetricFogController"]["fields"].value("m_TintColor", 1540);
            offsets::fog::m_bActive = classes["C_EnvVolumetricFogController"]["fields"].value("m_bActive", 1612);
            offsets::fog::m_fogColor = classes["C_GradientFog"]["fields"].value("m_fogColor", 1580);
            offsets::fog::m_bIsEnabled = classes["C_GradientFog"]["fields"].value("m_bIsEnabled", 1593);

            // bomb
            offsets::bomb::m_isPlanted = classes["C_PlantedC4"]["fields"].value("m_isPlanted", 0);
            offsets::bomb::m_bC4Activated = classes["C_PlantedC4"]["fields"].value("m_bC4Activated", 0);
            offsets::bomb::m_nBombSite = classes["C_PlantedC4"]["fields"].value("m_nBombSite", 0);

            // bone
            offsets::bone::m_modelState = classes["CSkeletonInstance"]["fields"].value("m_modelState", 0);

            // observer
            offsets::observerServices::m_iObserverMode = classes["CPlayer_ObserverServices"]["fields"].value("m_iObserverMode", 0);
            offsets::observerServices::m_hObserverTarget = classes["CPlayer_ObserverServices"]["fields"].value("m_hObserverTarget", 0);

            // glow (CGlowProperty)
            if (classes.contains("CGlowProperty") && classes["CGlowProperty"].contains("fields")) {
                auto& gf = classes["CGlowProperty"]["fields"];
                offsets::glow::m_iGlowType = gf.value("m_iGlowType", 0x30);
                offsets::glow::m_nGlowRange = gf.value("m_nGlowRange", 0x38);
                offsets::glow::m_glowColorOverride = gf.value("m_glowColorOverride", 0x40);
                offsets::glow::m_bEligibleForScreenHighlight = gf.value("m_bEligibleForScreenHighlight", 0x50);
                offsets::glow::m_bGlowing = gf.value("m_bGlowing", 0x51);
            }

            online_success = true;
            LOGF(INFO, "Successfully updated offsets online via auto-updater!");
        } catch (const std::exception& ex) {
            LOGF(WARNING, "Failed to parse online offsets, falling back: {}", ex.what());
        }
    } else {
        LOGF(WARNING, "Failed to fetch online offsets (r1={}, r2={}), falling back...", r1, r2);
    }

    if (!online_success) {
        LOGF(INFO, "Dumping offsets via local signature scan...");
        offsets::entityList          = (DWORD)(Scan(offsets::signatures::entityList,          client)  - client.base);
        offsets::viewMatrix          = (DWORD)(Scan(offsets::signatures::viewMatrix,          client)  - client.base);
        offsets::localPlayerController = (DWORD)(Scan(offsets::signatures::localPlayerController, client) - client.base);
        offsets::globalVars          = (DWORD)(Scan(offsets::signatures::globalVars,          client)  - client.base);
        offsets::plantedC4           = (DWORD)(Scan(offsets::signatures::plantedC4,           client)  - client.base);
        offsets::weaponC4            = (DWORD)(Scan(offsets::signatures::weaponC4,            client)  - client.base);
        offsets::buildNumber         = (DWORD)(Scan(offsets::signatures::buildNumber,         engine)  - engine.base);

        // Hardcoded fallback offsets (dumped 2026-08-15) if signature scan failed
        if (!offsets::entityList)          { LOGF(WARNING, "entityList sig failed, using hardcoded");          offsets::entityList          = 0x2554050; }
        if (!offsets::viewMatrix)          { LOGF(WARNING, "viewMatrix sig failed, using hardcoded");          offsets::viewMatrix          = 0x23AE550; }
        if (!offsets::localPlayerController){ LOGF(WARNING, "localPlayerController sig failed, using hardcoded"); offsets::localPlayerController = 0x2383DB0; }
        if (!offsets::localPlayerPawn)      { LOGF(WARNING, "localPlayerPawn sig failed, using hardcoded");       offsets::localPlayerPawn       = 0x23CB808; }
        if (!offsets::globalVars)          { LOGF(WARNING, "globalVars sig failed, using hardcoded");          offsets::globalVars          = 0x2094D38; }
        if (!offsets::plantedC4)           { LOGF(WARNING, "plantedC4 sig failed, using hardcoded");           offsets::plantedC4           = 0x2373898; }
        if (!offsets::weaponC4)            { LOGF(WARNING, "weaponC4 sig failed, using hardcoded");            offsets::weaponC4            = 0x2321DA0; }
        if (!offsets::buildNumber)         { LOGF(WARNING, "buildNumber sig failed, using hardcoded");         offsets::buildNumber         = 0x60F594;  }
        if (!offsets::attack)              { LOGF(WARNING, "attack button offset missing, using hardcoded");   offsets::attack              = 0x20BA100; }
    }

    LOGF(INFO, "Offsets active: entityList=0x{:X} viewMatrix=0x{:X} viewAngles=0x{:X} localPlayer=0x{:X} m_iIDEntIndex=0x{:X} attack=0x{:X}",
        offsets::entityList, offsets::viewMatrix, offsets::viewAngles, offsets::localPlayerController, offsets::pawn::m_iIDEntIndex, offsets::attack);

    return true;
}



DWORD64 Dumper::Scan(const std::string sig, ProcessModule module) {
    auto process = Engine::GetProcess();

    if (!process)
        return 0;

    DWORD offsets = 0;
    DWORD64 address = 0;
    std::vector<DWORD64> list;

    //list = process->FindSignature(module, sig.data());
    list = ScanMemory(sig, module.base, module.base + 0x4000000);

    if (!list.size())
        return 0;

    if (!process->read_raw(list.at(0) + 3, &offsets, sizeof(DWORD)))
        return 0;

    address = list.at(0) + offsets + 7;
    return address;
}

std::vector<WORD> Dumper::StrSigToArray(const std::string& sig) {
    std::istringstream iss(sig);
    std::vector<WORD> bytes;
    std::string byte_str;

    while (iss >> byte_str) {
        if (byte_str == "??" || byte_str == "?")
            bytes.push_back(256);
        else
            bytes.push_back(static_cast<WORD>(std::stoul(byte_str, nullptr, 16)));
    }
    return bytes;
}

void Dumper::GetNextArray(std::vector<short>& next, const std::vector<WORD>& signature)
{
    auto size = signature.size();
    for (int i = 0; i < size; i++)
        next[signature[i]] = i;
}

void Dumper::ScanBlock(byte* buffer, const std::vector<short>& next, const std::vector<WORD>& signature, DWORD64 start, DWORD size, std::vector<DWORD64>& result)
{
    auto process = Engine::GetProcess();

    if (!process->read_raw(start, buffer, size))
        return;

    int length = static_cast<int>(signature.size());

    for (DWORD i = 0, j, k; i < size;)
    {
        j = i; k = 0;

        for (; static_cast<int>(k) < length && j < size && (signature[k] == buffer[j] || signature[k] == 256); k++, j++);

        if (static_cast<int>(k) == length)
            result.push_back(start + i);

        if ((i + static_cast<DWORD>(length)) >= size)
            return;

        int Num = next[buffer[i + length]];
        if (Num == -1)
            i += (length - next[256]);
        else
            i += (length - Num);
    }
}

std::vector<DWORD64> Dumper::ScanMemory(const std::string& sig, DWORD64 start, DWORD64 end, int number)
{
    std::vector<DWORD64> result;
    std::vector<short> next(260, -1);

    auto process = Engine::GetProcess();

    if (!process)
        return result;

    byte* buffer = new byte[MAX_BLOCK_SIZE];

    auto signature = StrSigToArray(sig);
    if (!signature.size())
        return result;

    GetNextArray(next, signature);

    MEMORY_BASIC_INFORMATION mbi;
    while (VirtualQueryEx(process->handle_, reinterpret_cast<LPCVOID>(start), &mbi, sizeof(mbi)) != 0)
    {
        int searches = 0;
        auto size = mbi.RegionSize;

        while (size >= MAX_BLOCK_SIZE)
        {
            if (result.size() >= number) {
                delete[] buffer;
	            return result;
            }

            ScanBlock(buffer, next, signature, start + (MAX_BLOCK_SIZE * searches), MAX_BLOCK_SIZE, result);

            size -= MAX_BLOCK_SIZE;
            searches++;
        }

        ScanBlock(buffer, next, signature, start + (MAX_BLOCK_SIZE * searches), static_cast<DWORD>(size), result);

        start += mbi.RegionSize;

        if (result.size() >= number || end != 0 && start > end)
            break;
    }

	delete[] buffer;
	return result;
}