namespace offsets
{
	// client.dll
	inline DWORD entityList;
	inline DWORD viewMatrix;
	inline DWORD viewAngles = 0;
	inline DWORD localPlayerController;
	inline DWORD localPlayerPawn;
	inline DWORD globalVars;
	inline DWORD plantedC4;
	inline DWORD weaponC4;

	// Button offsets (from buttons.json — direct CS2 input memory)
	inline DWORD attack;   // CS2 attack button state — write 65537 to press, 256 to release
	inline DWORD jump;     // CS2 jump button state — write 65537 to press, 256 to release

	// engine2.dll
	inline DWORD buildNumber;

	namespace controller {
		inline std::ptrdiff_t m_iPing = 0x830; // uint32
		inline std::ptrdiff_t m_hPawn = 0x6BC; // CHandle<C_BasePlayerPawn>
		inline std::ptrdiff_t m_iDesiredFOV = 0x6F0; // uint32 - CBasePlayerController
		inline std::ptrdiff_t m_steamID = 0x780; // uint64
		inline std::ptrdiff_t m_iszPlayerName = 0x6F4; // char[128]
		inline std::ptrdiff_t m_bIsLocalPlayerController = 0x788; // bool
		inline std::ptrdiff_t m_pInGameMoneyServices = 0x810; // CCSPlayerController_InGameMoneyServices*
		inline std::ptrdiff_t m_iAccount = 0x40; // int32 - CCSPlayerController_InGameMoneyServices 
	}

	namespace pawn {
		inline std::ptrdiff_t m_vOldOrigin = 0x13B8; // Vector
		inline std::ptrdiff_t m_iHealth = 0x34C; // int32
		inline std::ptrdiff_t m_iTeamNum = 0x3E7; // uint8
		inline std::ptrdiff_t m_bIsScoped = 0x1C78; // bool
		inline std::ptrdiff_t m_ArmorValue = 0x1CA4; // int32
		inline std::ptrdiff_t m_bIsDefusing = 0x1C7A; // bool
		inline std::ptrdiff_t m_iIDEntIndex = 0x342C; // CEntityIndex
		inline std::ptrdiff_t m_vecAbsVelocity = 0x3F8; // Vector

		inline std::ptrdiff_t m_fFlags = 0x3F0; // uint32 - C_BaseEntity / C_CSPlayerPawn
		inline std::ptrdiff_t m_pGameSceneNode = 0x330; // CGameSceneNode*
		
		inline std::ptrdiff_t m_entitySpottedState = 0x11B0; // EntitySpottedState_t
		inline std::ptrdiff_t m_bSpottedByMask = 0xC; // uint32[2] - EntitySpottedState_t
		
		inline std::ptrdiff_t m_flFlashOverlayAlpha = 0x141C; // float32 - C_CSPlayerPawnBase 
		inline std::ptrdiff_t m_flFlashMaxAlpha = 0x150C; // float32 - C_CSPlayerPawnBase (5388)
		inline std::ptrdiff_t m_flFlashDuration = 0x1510; // float32 - C_CSPlayerPawnBase (5392)
		
		inline std::ptrdiff_t m_pWeaponServices = 0x1208; // CPlayer_WeaponServices*
		inline std::ptrdiff_t m_hActiveWeapon = 0x60; // CHandle<C_BasePlayerWeapon> - CPlayer_WeaponServices
		inline std::ptrdiff_t m_AttributeManager = 0x11A8; // C_AttributeContainer - C_EconEntity (parent of C_BasePlayerWeapon)
		inline std::ptrdiff_t m_Item = 0x50; // C_EconItemView - C_AttributeContainer
		inline std::ptrdiff_t m_iItemDefinitionIndex = 0x1BA; // uint16 - C_EconItemView
		inline std::ptrdiff_t m_iClip1 = 0x1700; // int32 - C_BasePlayerWeapon
		inline std::ptrdiff_t m_bInReload = 0x1814; // bool - C_CSWeaponBase
		inline std::ptrdiff_t m_pObserverServices = 0x1220; // CPlayer_ObserverServices*
		inline std::ptrdiff_t m_Glow = 0xDE0; // CGlowProperty - C_BaseModelEntity
		inline std::ptrdiff_t m_clrRender = 0xA73; // Color - C_BaseModelEntity
		inline std::ptrdiff_t m_pCameraServices = 0x11E0; // CPlayer_CameraServices*
	}

	namespace smoke {
		inline std::ptrdiff_t m_nSmokeEffectTickBegin = 0x1360; // int32 (4960)
		inline std::ptrdiff_t m_bDidSmokeEffect = 0x1364; // bool (4964)
		inline std::ptrdiff_t m_nVoxelFrameDataSize = 0x13A0; // int32 (5024)
		inline std::ptrdiff_t m_bSmokeVolumeDataReceived = 0x13A9; // bool (5033)
		inline std::ptrdiff_t m_bSmokeEffectSpawned = 0x13AA; // bool (5034)
	}

	namespace sky {
		inline std::ptrdiff_t m_vTintColor = 0x10AC; // Vector (4268)
		inline std::ptrdiff_t m_bEnabled = 0x10CC;   // bool (4300)
	}

	namespace fog {
		inline std::ptrdiff_t m_TintColor = 0x604;   // Color (1540)
		inline std::ptrdiff_t m_bActive = 0x64C;     // bool (1612)
		inline std::ptrdiff_t m_fogColor = 0x62C;    // Color (1580)
		inline std::ptrdiff_t m_bIsEnabled = 0x639;  // bool (1593)
	}

	namespace bomb {
		inline std::ptrdiff_t m_isPlanted = 0x8; // unk
		inline std::ptrdiff_t m_bC4Activated = 0x11E8; // bool
		inline std::ptrdiff_t m_nBombSite = 0x11A4; // int32

		inline std::ptrdiff_t m_vecAbsOrigin = 0xC8; // VectorWS - CGameSceneNode 
	}

	namespace bone {
		inline std::ptrdiff_t m_modelState = 0x140; // CModelState
	}

	namespace observerServices {
		inline std::ptrdiff_t m_iObserverMode = 0x48;
		inline std::ptrdiff_t m_hObserverTarget = 0x4C;
	}

	namespace cameraServices {
		inline std::ptrdiff_t m_iFOV = 0x210; // uint32
	}

	namespace glow {
		inline std::ptrdiff_t m_iGlowType = 0x30;
		inline std::ptrdiff_t m_nGlowRange = 0x38;
		inline std::ptrdiff_t m_glowColorOverride = 0x40;
		inline std::ptrdiff_t m_bEligibleForScreenHighlight = 0x50;
		inline std::ptrdiff_t m_bGlowing = 0x51;
	}

	namespace global {
		inline std::ptrdiff_t maxClients = 0x10;
		inline std::ptrdiff_t currentMapName = 0x180;
		inline std::ptrdiff_t currentTime = 0x2C;
	}

	namespace signatures
	{
		const std::string viewMatrix = "48 8D 0D ?? ?? ?? ?? 48 C1 E0 06";
		const std::string globalVars = "48 89 15 ?? ?? ?? ?? 48 89 42";
		const std::string entityList = "48 8B 0D ?? ?? ?? ?? 48 89 7C 24 ?? 8B FA C1 EB";
		const std::string localPlayerController = "48 8B 05 ?? ?? ?? ?? 41 89 BE";
		const std::string plantedC4 = "48 8B 1D ?? ?? ?? ?? 45 32 F6";
		const std::string weaponC4 =
			"48 89 05 ?? ?? ?? ?? "
			"F7 C1 ?? ?? ?? ?? "
			"74 ?? "
			"81 E1 ?? ?? ?? ?? "
			"89 0D ?? ?? ?? ?? "
			"8B 05 ?? ?? ?? ?? "
			"89 1D ?? ?? ?? ?? "
			"EB ?? "
			"48 8B 15 ?? ?? ?? ?? "
			"48 8B 5C 24 ?? "
			"FF C0 "
			"89 05 ?? ?? ?? ?? "
			"48 8B C6 48 89 34 EA 80 BE";

#if 0
		const std::string localPlayerPawn = "48 8D 05 ?? ?? ?? ?? C3 CC CC CC CC CC CC CC CC 48 83 EC ?? 8B 0D";

		const std::string csgoInput = "48 89 05 ?? ?? ?? ?? 0F 57 C0 0F 11 05";
		const std::string viewAngles = "F2 42 0F 10 84 28 ?? ?? ?? ??";
#endif

		const std::string buildNumber = "89 05 ?? ?? ?? ?? 48 8d 0d ?? ?? ?? ?? ff 15 ?? ?? ?? ?? 48 8b 0d";

	}
}