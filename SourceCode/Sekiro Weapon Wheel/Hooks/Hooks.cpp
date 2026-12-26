#include "Hooks.h"
#include "stdio.h"
#include "../Graphics/imgui/imgui.h"
#include <cstdint>
#include "../Functions/Functions.h"
#include "../Graphics/kiero/minhook/include/MinHook.h"

namespace Hooks {

	bool initialized = false;

	typedef __int64 (__fastcall* __timeStepSetter)(__int64 trash, __int64 FD4Time);
	__timeStepSetter timeStepSetter = (__timeStepSetter)(0x1411DF900);
	__timeStepSetter timeStepSetterOriginal = NULL;

	static void SafeSetTimeScale(uint64_t fd4Time) {
		__try {
			if (fd4Time) *(volatile float*)(fd4Time + 0x8) = 0.0047f;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}

	__int64 setTimeStep(__int64 trash, __int64 FD4Time) {
		if (wantTimeSlow && popupOpen)
		{
			SafeSetTimeScale((uint64_t)FD4Time);
		}
		return timeStepSetterOriginal ? timeStepSetterOriginal(trash, FD4Time) : 0;
	}

	/// <summary>
	/// It doesn't actually check duplicates, but returns some numbers that can be harnessed to
	/// skip prosthetic duplicate removal.
	/// </summary>
	typedef __int64 (__fastcall* __duplicateChecker)(unsigned int a1);
	__duplicateChecker checkDuplicate = (__duplicateChecker)(0x1408AFFC0);
	__duplicateChecker checkDuplicateOriginal = NULL;
	__int64 forceNonDuplicate(unsigned int a1) {
		return 0x9FFFFFFF;
	}

	/// <summary>
	/// 0x3/0x4 is left stick.
	/// 0x6/0x7 is right stick.
	/// 0xB/0xC is triggers
	/// </summary>
	typedef double (__fastcall* __analogGetter)(__int64 PadDevicePtr, int index);
	__analogGetter getAnalog = (__analogGetter)(0x141A8CBC0);
	__analogGetter getanalogOriginal = NULL;
	double hookAnalogInputs(__int64 PadDevicePtr, int index) {
		if (popupOpen && (index == 0x6 || index == 0x7)) {
			return 0.0;
		}
		return getanalogOriginal ? getanalogOriginal(PadDevicePtr, index) : 0.0;
	}

	typedef __int64 (__fastcall* __ActionRequest)(uint64_t a1, __int64 a2);
	__ActionRequest requestAction = (__ActionRequest)(0x140B2C190);
	__ActionRequest requestActionOriginal = NULL;
	bool skipRound = false;
	int hijackDelay = 3;

	static void SafeAdjustRequest(uint64_t actionRequestModule, bool doPlease, bool skip, bool doClear) {
		__try {
			if (!actionRequestModule) return;
			if (doPlease) {
				if (skip) {
					*(volatile int*)(actionRequestModule + 0x10) = 0x0;
				} else {
					*(volatile int*)(actionRequestModule + 0x10) |= 0x400;
				}
			}
			if (doClear) {
				*(volatile int*)(actionRequestModule + 0x10) &= ~0x1;
			}
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}

	__int64 hijackRequest(uint64_t actionRequestModule, __int64 a2) {
		bool doPlease = false, doSkip = false, doClear = false;
		if (pleaseSwitch)
		{
			doPlease = true;
			doSkip = skipRound;
			skipRound = !skipRound;
			pleaseSwitch = false;
		}
		if (!equipSuccess)
		{
			doClear = true;
			hijackDelay = 3;
		}
		SafeAdjustRequest(actionRequestModule, doPlease, doSkip, doClear);

		return requestActionOriginal ? requestActionOriginal(actionRequestModule, a2) : 0;
	}

	bool firstFree = false;
	typedef bool(__fastcall* __MenuChecker)();
	__MenuChecker menCheck = (__MenuChecker)(0x1408BC400);
	__MenuChecker menCheckOriginal = NULL;
	bool setInputCapture() {
		bool wantCapture = false;
		if (ImGui::GetCurrentContext() != nullptr) {
			ImGuiIO& io = ImGui::GetIO();
			if (io.WantCaptureMouse && !usingGamepad2 && popupOpen) {
				wantCapture = true;
			}
		}
		if (wantCapture)
		{
			firstFree = true;
			return true;
		}
		return menCheckOriginal ? menCheckOriginal() : false;
	}

	typedef __int64(__fastcall* __WeirdMenuManager)(__int64 a1, float a2);
	__WeirdMenuManager menInputDisable = (__WeirdMenuManager)(0x140D884F0);
	__WeirdMenuManager menInputDisableOriginal = NULL;
	__int64 setMenuCapture(__int64 a1, float a2) {
		if (ImGui::GetCurrentContext() != nullptr) {
			ImGuiIO& io = ImGui::GetIO();
			if (io.WantCaptureMouse && configPopupOpen)
			{
				return 1;
			}
		}
		return menInputDisableOriginal ? menInputDisableOriginal(a1, a2) : 0;
	}

	typedef bool(_fastcall* _GamePadInputParser)(uint64_t PadDevicePtr);
	_GamePadInputParser GamePadInputParser = (_GamePadInputParser)(0x141A8D3E0);
	_GamePadInputParser GamePadInputParserOriginal = NULL;

	static void SafeZeroSticks() {
		__try {
			uint64_t a = *(volatile uint64_t*)0x143F42850;
			if (!a) return;
			uint64_t b = *(volatile uint64_t*)(a + 0x18);
			if (!b) return;
			uint64_t c = *(volatile uint64_t*)(b + 0x10);
			if (!c) return;
			*(volatile float*)(c + 0x24C) = 0;
			*(volatile float*)(c + 0x250) = 0;
			*(volatile float*)(c + 0x258) = 0;
			*(volatile float*)(c + 0x25C) = 0;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}

	bool setGamePadInputCapture(uint64_t PadDevicePtr) {
		if (popupOpen) {
			SafeZeroSticks();
		}
		return GamePadInputParserOriginal ? GamePadInputParserOriginal(PadDevicePtr) : false;
	}

	typedef void(_fastcall* _UIMenuSetter)(int a, int b);
	_UIMenuSetter UIMenuSetter = (_UIMenuSetter)(0x1408C68B0);
	_UIMenuSetter UIMenuSetterOriginal = NULL;

	static void SafeInvokeUIMenuSetter(int a, int b) {
		__try {
			if (UIMenuSetterOriginal) UIMenuSetterOriginal(a, b);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}

	void setGameMenu(int a, int b) {
		if (!UIMenuSetterOriginal) return;
		if (a != 8) {
			SafeInvokeUIMenuSetter(a, b);
			return;
		}
		if (popupOpen) {
			SafeInvokeUIMenuSetter(a, 0);
			return;
		}
		SafeInvokeUIMenuSetter(a, b);
	}

	static bool InstallOneHook(const char* name, void* target, void* detour, void** original) {
		MH_STATUS cs = MH_CreateHook((LPVOID)target, (LPVOID)detour, (LPVOID*)original);
		if (cs != MH_OK) {
			ModLog("[hooks] CreateHook %s failed: MH_STATUS=%d", name, (int)cs);
			return false;
		}
		MH_STATUS es = MH_EnableHook((LPVOID)target);
		if (es != MH_OK) {
			ModLog("[hooks] EnableHook %s failed: MH_STATUS=%d", name, (int)es);
			return false;
		}
		ModLog("[hooks] %s OK (original=%p)", name, *original);
		return true;
	}

	/// <summary>
	/// Create and enable all the hooks, checking every MinHook return value.
	/// </summary>
	void createHooks() {
		MH_STATUS ms = MH_Initialize();
		ModLog("[hooks] MH_Initialize status=%d", (int)ms);
		if (ms != MH_OK && ms != MH_ERROR_ALREADY_INITIALIZED) {
			ModLog("[hooks] MinHook initialization failed; hooks disabled.");
			initialized = false;
			return;
		}

		int okCount = 0;
		if (InstallOneHook("menCheck", (void*)menCheck, (void*)&setInputCapture, (void**)&menCheckOriginal)) okCount++;
		if (InstallOneHook("getAnalog", (void*)getAnalog, (void*)&hookAnalogInputs, (void**)&getanalogOriginal)) okCount++;
		if (InstallOneHook("timeStepSetter", (void*)timeStepSetter, (void*)&setTimeStep, (void**)&timeStepSetterOriginal)) okCount++;
		if (InstallOneHook("checkDuplicate", (void*)checkDuplicate, (void*)&forceNonDuplicate, (void**)&checkDuplicateOriginal)) okCount++;
		if (InstallOneHook("requestAction", (void*)requestAction, (void*)&hijackRequest, (void**)&requestActionOriginal)) okCount++;
		if (InstallOneHook("menInputDisable", (void*)menInputDisable, (void*)&setMenuCapture, (void**)&menInputDisableOriginal)) okCount++;
		if (InstallOneHook("GamePadInputParser", (void*)GamePadInputParser, (void*)&setGamePadInputCapture, (void**)&GamePadInputParserOriginal)) okCount++;
		bool uiOk = InstallOneHook("UIMenuSetter", (void*)UIMenuSetter, (void*)&setGameMenu, (void**)&UIMenuSetterOriginal);
		if (uiOk) okCount++;

		// Wheel can only safely open once input/menu hooks and UIMenuSetter are active.
		initialized = (okCount >= 6) && uiOk && (menCheckOriginal != NULL);
		ModLog("[hooks] createHooks finished: enabled=%d/8, wheelAllowed=%d", okCount, (int)initialized);
	}

	bool hooksInitialized() {
		return initialized;
	}

}
