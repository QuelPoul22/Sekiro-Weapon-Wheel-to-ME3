// Sekiro Weapon Wheel - Simplified Chinese fork
// Upstream author: Tmsrise (https://www.nexusmods.com/sekiro/mods/1058)
// Original copyright and third-party notices belong to their respective authors.
//
// ModEngine3 native-DLL port.
//
// The original build masqueraded as dinput8.dll and proxied the DirectInput 8
// exports to the real system library. ModEngine3 injects native mods directly
// through LoadLibrary, so no proxy exports are required anymore. This entry
// point only spawns the worker thread that performs the actual mod
// initialization.
#include "application.h"
#include "respath.h"
#include <Windows.h>
#include <fstream>
#include <string>
#include <cstring>

void CreateConsole()
{
	AllocConsole();

	FILE* fp;

	freopen_s(&fp, "CONOUT$", "w", stdout);
	freopen_s(&fp, "CONIN$", "r", stdin);

	SetConsoleTitleA("Sekiro Mod Console");
}

void ModLog(const char* fmt, ...);

// Heavy initialization runs on a plain Win32 thread (no global std::thread object,
// so process shutdown never triggers std::terminate() -> abort()).
static DWORD WINAPI ModWorkerThread(LPVOID) {
	try {
		std::string chainPath;
		{
			std::ifstream in(ResPathUtil::Res("WeaponWheelResources/chainload.txt"));
			std::string line;
			if (std::getline(in, line)) {
				size_t start = line.find_first_not_of(" \t\r\n");
				size_t end = line.find_last_not_of(" \t\r\n");
				if (start != std::string::npos && end != std::string::npos)
					chainPath = line.substr(start, end - start + 1);
			}
		}
		if (!chainPath.empty()) {
			// Use explicit ANSI loader; chainPath comes from local chainload.txt
			LoadLibraryA(chainPath.c_str());
		}
		ApplicationLoader::init();
	}
	catch (...) {
		ModLog("[WeaponWheel] ModWorkerThread caught unhandled C++ exception.");
	}
	return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {

	switch (fdwReason)
	{
	case DLL_PROCESS_ATTACH:
		DisableThreadLibraryCalls(hinstDLL);
		{
			// CreateThread returns immediately; worker executes after DllMain returns.
			HANDLE hWorker = CreateThread(NULL, 0, ModWorkerThread, NULL, 0, NULL);
			if (hWorker) CloseHandle(hWorker);
		}
#if _DEBUG
		CreateConsole();
#endif
		break;

	case DLL_PROCESS_DETACH:
		break;
	}

	return TRUE;
}
