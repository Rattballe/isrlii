#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>

using f_LoadLibraryA   = HINSTANCE(WINAPI*)(const char* lpLibFilename);
using f_GetProcAddress = FARPROC(WINAPI*)(HMODULE hModule, LPCSTR lpProcName);
using f_DLL_ENTRY_POINT = BOOL(WINAPI*)(void* hDll, DWORD dwReason, void* pReserved);

struct MANUAL_MAPPING_DATA {
    f_LoadLibraryA   pLoadLibraryA;
    f_GetProcAddress pGetProcAddress;
    BYTE*            pBase;
    HINSTANCE        hMod;
};

#pragma runtime_checks("", off)
#pragma optimize("", off)
static void __stdcall Shellcode(MANUAL_MAPPING_DATA* pData) {
    if (!pData || !pData->pBase)
        return;

    BYTE* pBase = pData->pBase;
    auto* pOpt = &reinterpret_cast<IMAGE_NT_HEADERS*>(
        pBase + reinterpret_cast<IMAGE_DOS_HEADER*>(pBase)->e_lfanew)->OptionalHeader;

    auto _LoadLibraryA   = pData->pLoadLibraryA;
    auto _GetProcAddress = pData->pGetProcAddress;
    auto _DllMain        = reinterpret_cast<f_DLL_ENTRY_POINT>(pBase + pOpt->AddressOfEntryPoint);

    // 1. Base Relocations
    BYTE* LocationDelta = pBase - pOpt->ImageBase;
    if (LocationDelta && pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].Size) {
        auto* pRelocData = reinterpret_cast<IMAGE_BASE_RELOCATION*>(
            pBase + pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].VirtualAddress);
        const BYTE* pRelocEnd = reinterpret_cast<BYTE*>(pRelocData) +
            pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].Size;

        while (reinterpret_cast<BYTE*>(pRelocData) < pRelocEnd && pRelocData->SizeOfBlock) {
            UINT AmountOfEntries = (pRelocData->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(WORD);
            WORD* pRelativeInfo = reinterpret_cast<WORD*>(pRelocData + 1);

            for (UINT i = 0; i < AmountOfEntries; ++i) {
                if ((pRelativeInfo[i] >> 12) == IMAGE_REL_BASED_DIR64) {
                    UINT_PTR* pPatch = reinterpret_cast<UINT_PTR*>(
                        pBase + pRelocData->VirtualAddress + (pRelativeInfo[i] & 0xFFF));
                    *pPatch += reinterpret_cast<UINT_PTR>(LocationDelta);
                }
            }
            pRelocData = reinterpret_cast<IMAGE_BASE_RELOCATION*>(
                reinterpret_cast<BYTE*>(pRelocData) + pRelocData->SizeOfBlock);
        }
    }

    // 2. Imports
    if (pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].Size) {
        auto* pImportDescr = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(
            pBase + pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);

        while (pImportDescr->Name) {
            char* szMod = reinterpret_cast<char*>(pBase + pImportDescr->Name);
            HINSTANCE hDll = _LoadLibraryA(szMod);

            ULONG_PTR* pThunkRef = reinterpret_cast<ULONG_PTR*>(pBase + pImportDescr->OriginalFirstThunk);
            ULONG_PTR* pFuncRef  = reinterpret_cast<ULONG_PTR*>(pBase + pImportDescr->FirstThunk);
            if (!pThunkRef)
                pThunkRef = pFuncRef;

            for (; *pThunkRef; ++pThunkRef, ++pFuncRef) {
                if (IMAGE_SNAP_BY_ORDINAL(*pThunkRef)) {
                    *pFuncRef = reinterpret_cast<ULONG_PTR>(
                        _GetProcAddress(hDll, reinterpret_cast<char*>(*pThunkRef & 0xFFFF)));
                } else {
                    auto* pImport = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(pBase + (*pThunkRef));
                    *pFuncRef = reinterpret_cast<ULONG_PTR>(_GetProcAddress(hDll, pImport->Name));
                }
            }
            ++pImportDescr;
        }
    }

    // 3. TLS Callbacks
    if (pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].Size) {
        auto* pTLS = reinterpret_cast<IMAGE_TLS_DIRECTORY*>(
            pBase + pOpt->DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].VirtualAddress);
        auto* pCallback = reinterpret_cast<PIMAGE_TLS_CALLBACK*>(pTLS->AddressOfCallBacks);
        for (; pCallback && *pCallback; ++pCallback) {
            (*pCallback)(pBase, DLL_PROCESS_ATTACH, nullptr);
        }
    }

    // 4. DllMain
    _DllMain(pBase, DLL_PROCESS_ATTACH, nullptr);
    pData->hMod = reinterpret_cast<HINSTANCE>(pBase);
}
static void ShellcodeEnd() {}
#pragma optimize("", on)
#pragma runtime_checks("", restore)

static DWORD FindProcessId(const char* processName) {
    DWORD pid = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return 0;

    PROCESSENTRY32 pe{};
    pe.dwSize = sizeof(pe);
    if (Process32First(snap, &pe)) {
        do {
            if (_stricmp(pe.szExeFile, processName) == 0) {
                pid = pe.th32ProcessID;
                break;
            }
        } while (Process32Next(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

static std::string GetDllPath() {
    char exePath[MAX_PATH]{};
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    std::string dir(exePath);
    size_t pos = dir.find_last_of("\\/");
    if (pos != std::string::npos)
        dir = dir.substr(0, pos + 1);
    return dir + "israeli-cheeto-v2-app.dll";
}

static bool ManualMap(HANDLE hProc, const std::vector<BYTE>& rawData) {
    if (rawData.size() < sizeof(IMAGE_DOS_HEADER))
        return false;

    auto* pDos = reinterpret_cast<const IMAGE_DOS_HEADER*>(rawData.data());
    if (pDos->e_magic != IMAGE_DOS_SIGNATURE)
        return false;

    auto* pNt = reinterpret_cast<const IMAGE_NT_HEADERS*>(rawData.data() + pDos->e_lfanew);
    if (pNt->Signature != IMAGE_NT_SIGNATURE || pNt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64)
        return false;

    const auto& opt = pNt->OptionalHeader;

    BYTE* pTargetBase = reinterpret_cast<BYTE*>(
        VirtualAllocEx(hProc, nullptr, opt.SizeOfImage, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!pTargetBase) {
        std::cout << "[ERR] VirtualAllocEx failed (" << GetLastError() << ")\n";
        return false;
    }

    // Write PE headers
    if (!WriteProcessMemory(hProc, pTargetBase, rawData.data(), opt.SizeOfHeaders, nullptr)) {
        std::cout << "[ERR] WriteProcessMemory (headers) failed (" << GetLastError() << ")\n";
        VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE);
        return false;
    }

    // Write sections
    const IMAGE_SECTION_HEADER* pSec = IMAGE_FIRST_SECTION(pNt);
    for (WORD i = 0; i < pNt->FileHeader.NumberOfSections; ++i, ++pSec) {
        if (pSec->SizeOfRawData) {
            if (!WriteProcessMemory(hProc, pTargetBase + pSec->VirtualAddress,
                rawData.data() + pSec->PointerToRawData, pSec->SizeOfRawData, nullptr)) {
                std::cout << "[ERR] WriteProcessMemory (section) failed (" << GetLastError() << ")\n";
                VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE);
                return false;
            }
        }
    }

    // Prepare mapping data
    MANUAL_MAPPING_DATA data{};
    data.pLoadLibraryA   = LoadLibraryA;
    data.pGetProcAddress = GetProcAddress;
    data.pBase           = pTargetBase;
    data.hMod            = nullptr;

    void* pMappingData = VirtualAllocEx(hProc, nullptr, sizeof(MANUAL_MAPPING_DATA), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pMappingData || !WriteProcessMemory(hProc, pMappingData, &data, sizeof(data), nullptr)) {
        std::cout << "[ERR] Failed to allocate/write mapping data\n";
        VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE);
        return false;
    }

    size_t shellcodeSize = reinterpret_cast<BYTE*>(ShellcodeEnd) - reinterpret_cast<BYTE*>(Shellcode);
    if (shellcodeSize < 64 || shellcodeSize > 0x2000)
        shellcodeSize = 0x1000;

    void* pShellcode = VirtualAllocEx(hProc, nullptr, shellcodeSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!pShellcode || !WriteProcessMemory(hProc, pShellcode, Shellcode, shellcodeSize, nullptr)) {
        std::cout << "[ERR] Failed to allocate/write shellcode\n";
        VirtualFreeEx(hProc, pMappingData, 0, MEM_RELEASE);
        VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE);
        return false;
    }

    HANDLE hThread = CreateRemoteThread(hProc, nullptr, 0,
        reinterpret_cast<LPTHREAD_START_ROUTINE>(pShellcode), pMappingData, 0, nullptr);
    if (!hThread) {
        std::cout << "[ERR] CreateRemoteThread failed (" << GetLastError() << ")\n";
        VirtualFreeEx(hProc, pShellcode, 0, MEM_RELEASE);
        VirtualFreeEx(hProc, pMappingData, 0, MEM_RELEASE);
        VirtualFreeEx(hProc, pTargetBase, 0, MEM_RELEASE);
        return false;
    }

    WaitForSingleObject(hThread, INFINITE);
    CloseHandle(hThread);

    MANUAL_MAPPING_DATA outData{};
    ReadProcessMemory(hProc, pMappingData, &outData, sizeof(outData), nullptr);

    VirtualFreeEx(hProc, pShellcode, 0, MEM_RELEASE);
    VirtualFreeEx(hProc, pMappingData, 0, MEM_RELEASE);

    if (!outData.hMod) {
        std::cout << "[ERR] Manual map shellcode did not complete.\n";
        return false;
    }

    std::cout << "[INF] Manual mapped at 0x" << std::hex << reinterpret_cast<uintptr_t>(outData.hMod) << std::dec << "\n";
    return true;
}

int main() {
    SetConsoleTitleA("israeli cheeto - Manual Map Loader");

    std::string dllPath = GetDllPath();
    std::ifstream file(dllPath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::cout << "[ERR] Could not open DLL: " << dllPath << "\n";
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 1;
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    std::vector<BYTE> rawData(static_cast<size_t>(size));
    if (!file.read(reinterpret_cast<char*>(rawData.data()), size)) {
        std::cout << "[ERR] Failed to read DLL file.\n";
        std::cin.get();
        return 1;
    }
    file.close();

    std::cout << "[INF] Waiting for cs2.exe...\n";
    DWORD pid = 0;
    while ((pid = FindProcessId("cs2.exe")) == 0) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::cout << "[INF] Found cs2.exe (PID: " << pid << "), manual mapping...\n";

    HANDLE hProc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!hProc) {
        std::cout << "[ERR] Failed to open cs2.exe (Error " << GetLastError() << "). Try running as Administrator.\n";
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 1;
    }

    bool ok = ManualMap(hProc, rawData);
    CloseHandle(hProc);

    if (!ok) {
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 1;
    }

    std::cout << "[INF] Successfully injected! Press INSERT or R-SHIFT in-game to open the menu.\n";
    std::this_thread::sleep_for(std::chrono::seconds(3));
    return 0;
}
