#pragma once
#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <format>
#include <windows.h>
#include <DbgHelp.h>

#pragma comment(lib, "DbgHelp.lib")

class c_exception_handler
{
public:
	static void write_minidump(EXCEPTION_POINTERS* info)
	{
		HANDLE hDump = CreateFileA("crash.dmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (hDump != INVALID_HANDLE_VALUE)
		{
			MINIDUMP_EXCEPTION_INFORMATION mdei;
			mdei.ThreadId = GetCurrentThreadId();
			mdei.ExceptionPointers = info;
			mdei.ClientPointers = FALSE;

			MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hDump, MiniDumpNormal, &mdei, NULL, NULL);
			CloseHandle(hDump);
		}
	}

	static void log_file(const std::string& output)
	{
		const std::string file_name = "crashlog.txt";
		std::ofstream output_file(file_name, std::ios::app);
		if (output_file.is_open())
		{
			output_file << output << "\n";
			output_file.flush();
		}
	}

	static long __stdcall handler(EXCEPTION_POINTERS* info)
	{
		if (!info || !info->ExceptionRecord)
			return EXCEPTION_CONTINUE_SEARCH;

		const auto code = info->ExceptionRecord->ExceptionCode;

		// Filter out standard non-crash exceptions (like RPC, debugger notifications, MSVC C++ exceptions)
		if (code == 0xE06D7363 || code == 0x406D1388 || code == 0x000006BA)
			return EXCEPTION_CONTINUE_SEARCH;

		const auto address = (uintptr_t)info->ExceptionRecord->ExceptionAddress;

		char module_name[MAX_PATH] = "Unknown";
		HMODULE hMod = NULL;
		GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			(LPCSTR)address, &hMod);
		if (hMod)
			GetModuleFileNameA(hMod, module_name, sizeof(module_name));

		uintptr_t mod_base = (uintptr_t)hMod;
		uintptr_t offset = mod_base ? (address - mod_base) : address;

		std::string fault_type = "UNKNOWN";
		std::string extra_info = "";

		switch (code)
		{
		case EXCEPTION_ACCESS_VIOLATION:
		{
			fault_type = "ACCESS_VIOLATION";
			if (info->ExceptionRecord->NumberParameters >= 2)
			{
				auto access_type = info->ExceptionRecord->ExceptionInformation[0];
				auto access_addr = info->ExceptionRecord->ExceptionInformation[1];
				extra_info = std::format(" | Operation: {} target address: 0x{:X}",
					access_type == 0 ? "READ" : (access_type == 1 ? "WRITE" : "EXECUTE"),
					access_addr);
			}
			break;
		}
		case EXCEPTION_ILLEGAL_INSTRUCTION: fault_type = "ILLEGAL_INSTRUCTION"; break;
		case EXCEPTION_INT_DIVIDE_BY_ZERO: fault_type = "INT_DIVIDE_BY_ZERO"; break;
		case EXCEPTION_STACK_OVERFLOW: fault_type = "STACK_OVERFLOW"; break;
		default:
			fault_type = std::format("0x{:08X}", code);
			break;
		}

		std::string report = std::format(
			"================== CRASH REPORT ==================\n"
			"Exception Code: 0x{:08X} ({})\n"
			"Crash Address:  0x{:X} ({} + 0x{:X}){}\n"
			"Thread ID:      {}\n"
			"Registers:\n"
			"  RAX: 0x{:016X}  RBX: 0x{:016X}  RCX: 0x{:016X}\n"
			"  RDX: 0x{:016X}  RSI: 0x{:016X}  RDI: 0x{:016X}\n"
			"  RBP: 0x{:016X}  RSP: 0x{:016X}  RIP: 0x{:016X}\n"
			"  R8:  0x{:016X}  R9:  0x{:016X}  R10: 0x{:016X}\n"
			"  R11: 0x{:016X}  R12: 0x{:016X}  R13: 0x{:016X}\n"
			"  R14: 0x{:016X}  R15: 0x{:016X}\n"
			"==================================================",
			code, fault_type,
			address, module_name, offset, extra_info,
			GetCurrentThreadId(),
			info->ContextRecord->Rax, info->ContextRecord->Rbx, info->ContextRecord->Rcx,
			info->ContextRecord->Rdx, info->ContextRecord->Rsi, info->ContextRecord->Rdi,
			info->ContextRecord->Rbp, info->ContextRecord->Rsp, info->ContextRecord->Rip,
			info->ContextRecord->R8,  info->ContextRecord->R9,  info->ContextRecord->R10,
			info->ContextRecord->R11, info->ContextRecord->R12, info->ContextRecord->R13,
			info->ContextRecord->R14, info->ContextRecord->R15
		);

		log_file(report);
		write_minidump(info);

		return EXCEPTION_CONTINUE_SEARCH;
	}

	static bool setup()
	{
		// SetUnhandledExceptionFilter handles unhandled crashes even when VEH might be bypassed
		SetUnhandledExceptionFilter(handler);

		// Also register as Vectored Exception Handler
		AddVectoredExceptionHandler(1, handler);

		return true;
	}
};