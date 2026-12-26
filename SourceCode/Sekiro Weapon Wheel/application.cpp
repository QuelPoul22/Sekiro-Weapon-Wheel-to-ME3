#include "application.h"
#include "Functions/Functions.h"

extern bool imguiInit;

CApplicationCore* SekiroApp = nullptr;
void ApplicationLoader::init() {

	SekiroApp = new CApplicationCore();
	ModLog("[init] graphicsInit starting");
	bool gOk = graphicsInit();
	ModLog("[init] graphicsInit result=%d", (int)gOk);

	// Instead of a blind Sleep(10000) (during which Present runs with uninitialized
	// menu hooks), wait for ImGui to actually initialize on the render thread.
	for (int i = 0; i < 900 && !imguiInit; i++) {
		Sleep(100);
	}
	// Give ImGui a few more frames and let font atlas / textures settle.
	Sleep(1500);

	ModLog("[init] creating hooks after imguiInit=%d", (int)imguiInit);
	try {
		Hooks::createHooks();
	}
	catch (...) {
		ModLog("[init] Exception while creating hooks.");
	}
}
