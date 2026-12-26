#pragma once
#include "CGraphics.h"
#include "PieMenu.h"
#include "ImGuiTheme.h"
#include "../Hooks/Hooks.h"
#include "../Functions/Functions.h"
#include "../respath.h"
#include <string>
#include <thread>
#include <future>
#include <algorithm>
#include <fstream>

bool graphicsInit() {
	for (int attempt = 0; attempt < 300; attempt++)
	{
		kiero::Status::Enum st = kiero::init(kiero::RenderType::D3D11);
		if (st == kiero::Status::Success)
		{
			kiero::Status::Enum bst = kiero::bind(8, (void**)&oPresent, hkPresent);
			ModLog("[gfx] kiero bind status=%d oPresent=%p", (int)bst, (void*)oPresent);
			if (bst == kiero::Status::Success && oPresent != nullptr) {
				return true;
			}
			return false;
		}
		Sleep(100);
	}
	ModLog("[gfx] kiero init timed out after 300 attempts.");
	return false;
}

clock_t start = 0;
float alpha = 0;
int alphaIndex = 0;
bool usingGamepad2;
bool analogueTriggerState = 0;
bool wantTimeSlow;
bool wantHotKeys;
bool triggerSetting;
int operatingMode;
#define SLOT_COUNT_MIN 6
#define SLOT_COUNT_MAX 10
bool imguiInit = false;
bool equipSuccess = true;
int lastAttemptedEquip = 0;
int my_image_width = 0;
int my_image_height = 0;
ImFont* font;
std::vector<EquipmentStruct> wheelItems;
std::vector<EquipmentStruct> fileItems;
bool wheelChecked = false;
bool fileTimeSlow = false;
bool fileHotKeys = false;
int fileOperatingMode = 0;
uint64_t inputAddr = 0;

HRESULT __stdcall hkPresent(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags)
{
	if (!imguiInit)
	{
		if (SUCCEEDED(pSwapChain->GetDevice(__uuidof(ID3D11Device), (void**)&pDevice)))
		{
			if (!pDevice) return oPresent(pSwapChain, SyncInterval, Flags);
			pDevice->GetImmediateContext(&pContext);
			DXGI_SWAP_CHAIN_DESC sd;
			pSwapChain->GetDesc(&sd);
			window = sd.OutputWindow;
			ID3D11Texture2D* pBackBuffer = NULL;
			if (FAILED(pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&pBackBuffer)) || !pBackBuffer)
			{
				pDevice->Release();
				pDevice = NULL;
				return oPresent(pSwapChain, SyncInterval, Flags);
			}
			pDevice->CreateRenderTargetView(pBackBuffer, NULL, &mainRenderTargetView);
			pBackBuffer->Release();
			oWndProc = (WNDPROC)SetWindowLongPtr(window, GWLP_WNDPROC, (LONG_PTR)WndProc);
			
			ImGui::CreateContext();
			ImGuiIO& io = ImGui::GetIO();
			io.ConfigFlags = ImGuiConfigFlags_NoMouseCursorChange;
			ImGui_ImplWin32_Init(window);
			ImGui_ImplDX11_Init(pDevice, pContext);

			embraceTheDarkness();

			// Font setup: merge full Simplified Chinese glyphs into the Latin base font
			// (ChineseFull covers all UI strings). Never overwrite font with NULL.
			ImFontConfig config;
			ImFont* baseFont = io.Fonts->AddFontFromFileTTF(ResPathUtil::Res("WeaponWheelResources/NotoSans.ttf").c_str(), 28, NULL, io.Fonts->GetGlyphRangesDefault());
			if (baseFont) {
				config.MergeMode = true;
				io.Fonts->AddFontFromFileTTF(ResPathUtil::Res("WeaponWheelResources/NotoSansSC-Bold.otf").c_str(), 28, &config, io.Fonts->GetGlyphRangesChineseFull());
				font = baseFont;
			}
			else {
				font = io.Fonts->AddFontFromFileTTF(ResPathUtil::Res("WeaponWheelResources/NotoSansSC-Bold.otf").c_str(), 28, NULL, io.Fonts->GetGlyphRangesChineseFull());
			}
			if (!font) font = io.Fonts->AddFontDefault();

			try {
				std::ifstream in;
				in.open(ResPathUtil::Res("WeaponWheelResources/wheelItems.txt"));
				std::string content;
				
				while (in >> content)
				{
					try {
						int fileRealID = std::stoi(content);
						if (fileRealID > 0 && fileRealID < 100000)
						{
							fileItems.emplace_back("", fileRealID, ImageInfoStruct());
						}
					} catch (...) {}
				}
				in.close();
				std::ifstream in2;
				in2.open(ResPathUtil::Res("WeaponWheelResources/settings.txt"));
				if (in2.good()) {
					int slowInt = 0, hotInt = 0, modeInt = 0;
					if (in2 >> slowInt >> hotInt >> modeInt) {
						wantTimeSlow = slowInt != 0;
						wantHotKeys = hotInt != 0;
						operatingMode = modeInt;
					}
				}
				in2.close();
			}
			catch (...) {}
			fileTimeSlow = wantTimeSlow;
			fileHotKeys = wantHotKeys;
			fileOperatingMode = operatingMode;
			if (fileItems.size() < SLOT_COUNT_MIN)
			{
				for (size_t i = 0; i < SLOT_COUNT_MIN; i++)
				{
					wheelItems.emplace_back("", 5000, ImageInfoStruct());
				}
			}
			else {
				for (size_t i = 0; i < fileItems.size(); i++)
					wheelItems.push_back(fileItems[i]);
			}


			imguiInit = true;
			ModLog("[gfx] ImGui init complete, font=%p", (void*)font);

		}
		else
			return oPresent(pSwapChain, SyncInterval, Flags);
	}

	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

	float reference_res = 900;
	float reference_scale = 0.5;
	float desired_scale = io.DisplaySize.y / (reference_res / reference_scale);
	if (desired_scale && font)
	{
		font->Scale = desired_scale;

	}

	//ImGui::ShowDemoWindow();
	//do stuff
	if (!loadedIn())
	{
		ImGuiWindowFlags flags = ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBringToFrontOnFocus;
		ImGui::Begin("模组调试", NULL, flags);
		ImGui::SetWindowPos(ImVec2(io.DisplaySize.x / 2 - ImGui::GetWindowWidth() / 2, 0));
		ImGui::Text("武器轮盘操作：十字键下 + 右摇杆，或 Tab + 鼠标。进入游戏后本提示会自动消失（若未消失，请将只狼更新至 v1.06 版本）。");
		ImGui::End();
		wheelChecked = false;

	}

	if (loadedIn())
	{

		if (!wheelChecked)
		{
			// Use local cached PNG icons. Never flip wheelChecked back to false so
			// this cannot become an infinite per-frame retry loop.
			wheelChecked = true;
			for (size_t i = 0; i < wheelItems.size(); i++)
			{
				if (!validateItem(wheelItems[i].realID)) {
					wheelItems[i].realID = 5000;
				}
				wheelItems[i].image = *getImageFromRealID(wheelItems[i].realID);
			}
			ModLog("[gfx] wheel items validated in-game");
		}

#if 0
		ImGui::Begin("Mod Debug", NULL, ImGuiWindowFlags_AlwaysAutoResize);
		ImGui::InputScalar("Resource Address", ImGuiDataType_U64, &inputAddr, NULL, NULL, "%llx", ImGuiInputTextFlags_CharsHexadecimal);

		uint64_t ptr = *(uint64_t*)(0x143D98F10);
		ptr = *(uint64_t*)(ptr + 0x58);
		ptr = *(uint64_t*)(ptr + 0xC30);
		ptr = *(uint64_t*)(ptr + 0x80);




		uint64_t sb_icon_RV = *(uint64_t*)(ptr + 0x138);
		sb_icon_RV = *(uint64_t*)(sb_icon_RV + 0x68);
		sb_icon_RV = *(uint64_t*)(sb_icon_RV + 0x10);
		sb_icon_RV = *(uint64_t*)(sb_icon_RV + 0x48);
		sb_icon_RV = *(uint64_t*)(sb_icon_RV + 0x10);

		uint64_t sb_boss_RV = *(uint64_t*)(ptr + 0x108);
		sb_boss_RV = *(uint64_t*)(sb_boss_RV + 0x68);
		sb_boss_RV = *(uint64_t*)(sb_boss_RV + 0x10);
		sb_boss_RV = *(uint64_t*)(sb_boss_RV + 0x48);
		sb_boss_RV = *(uint64_t*)(sb_boss_RV + 0x10);

		uint64_t sb_icon2_RV = *(uint64_t*)(ptr + 0x140);
		sb_icon2_RV = *(uint64_t*)(sb_icon2_RV + 0x68);
		sb_icon2_RV = *(uint64_t*)(sb_icon2_RV + 0x10);
		sb_icon2_RV = *(uint64_t*)(sb_icon2_RV + 0x48);
		sb_icon2_RV = *(uint64_t*)(sb_icon2_RV + 0x10);

		uint64_t sb_icon3_RV = *(uint64_t*)(ptr + 0x148);
		sb_icon3_RV = *(uint64_t*)(sb_icon3_RV + 0x68);
		sb_icon3_RV = *(uint64_t*)(sb_icon3_RV + 0x10);
		sb_icon3_RV = *(uint64_t*)(sb_icon3_RV + 0x48);
		sb_icon3_RV = *(uint64_t*)(sb_icon3_RV + 0x10);

		uint64_t sb_icon4_RV = *(uint64_t*)(ptr + 0x150);
		sb_icon4_RV = *(uint64_t*)(sb_icon4_RV + 0x68);
		sb_icon4_RV = *(uint64_t*)(sb_icon4_RV + 0x10);
		sb_icon4_RV = *(uint64_t*)(sb_icon4_RV + 0x48);
		sb_icon4_RV = *(uint64_t*)(sb_icon4_RV + 0x10);


		ImGui::SetWindowPos(ImVec2(io.DisplaySize.x / 2 - ImGui::GetWindowWidth() / 2, 0));
		if (ImGui::Button("icon id test"))
		{
			printf("%d\n", GetRealIconIDFromRealID(5100));
			printf("%d\n", GetRealIconIDFromRealID(5200));

		}
		ImGui::Text("Memory Texture Test");
		if (inputAddr && ImGui::IsKeyDown(ImGuiKey_LeftAlt))
		{
			printf("%llx\n", inputAddr);
			ID3D11ShaderResourceView* texture = (ID3D11ShaderResourceView*)inputAddr;
			ImGui::Image((void*)texture, ImVec2(1024 / 4, 2048 / 4));
		}
		else {
			ID3D11ShaderResourceView* texture = (ID3D11ShaderResourceView*)sb_boss_RV;
			ImGui::Image((void*)texture, ImVec2(2048 / 4, 2048 / 4));
			//
			texture = (ID3D11ShaderResourceView*)sb_icon_RV;
			ImGui::Image((void*)texture, ImVec2(4096 / 4, 2048 / 4));
			//
			texture = (ID3D11ShaderResourceView*)sb_icon2_RV;
			ImGui::Image((void*)texture, ImVec2(252, 252), ImVec2(768.0f/1024.0f, 0.0f), ImVec2(1020.0f/1024.0f, 252.0f/2048.0f));
			//
			texture = (ID3D11ShaderResourceView*)sb_icon3_RV;
			ImGui::Image((void*)texture, ImVec2(4096 / 4, 2048 / 4));
			//
			texture = (ID3D11ShaderResourceView*)sb_icon4_RV;
			ImGui::Image((void*)texture, ImVec2(1024 / 4, 2048 / 4));
		}

		ImGui::End();
#endif
		//TESTING GROUND
		WeaponWheelSettings();

		ImGui::SetNextWindowPos({ -100, -100 }); //weird black box fix
		int artIndexSelected = -1;
		int prostheticIndexSelected = -1;


		for (size_t i = 0; i < wheelItems.size(); i++) //sets highlight to whatever is currently equipped.
		{
			int itemIconID = iconIDCalculator(wheelItems[i].realID);
			if (itemIconID == getCurrentEquippedIconID(COMBAT_ART_SLOT))
			{
				artIndexSelected = i;
			}
			if (itemIconID == getCurrentEquippedIconID(getActiveProstheticSlot()))
			{
				prostheticIndexSelected = i;
				//printf("PROSTHETICINDEXSELECTED: %d", prostheticIndexSelected); 
			}
		}
		if (Hooks::hooksInitialized() && !ImGui::IsAnyItemHovered() && (ImGui::IsKeyDown(ImGui::GetKeyIndex(ImGuiKey_Tab)) || ImGui::IsKeyDown(ImGuiKey_GamepadDpadDown)) && getGameMenuState() == 0 && getOtherMenuStates() == 0)
		{
			if (ImGui::IsKeyDown(ImGuiKey_GamepadDpadDown))
			{
				usingGamepad2 = true;
			}
			else
			{
				usingGamepad2 = false;
			}
			ImGui::OpenPopup("##piepopup");
			popupOpen = true;
			Hooks::setGameMenu(8, 0);
			analogueTriggerState = 1;
		}
		else
		{
			popupOpen = false;
			if (!equipSuccess)
			{
				printf("ATTEMPTING LAST EQUIP: %d \n", lastAttemptedEquip);
				equipSuccess = attemptEquip(lastAttemptedEquip);
				if (equipSuccess && lastAttemptedEquip < 10000)
				{
					SafeGUISound(0x29, 0x64);

				}
			}
		}
		
		ImVec2 windowCenter = ImVec2(io.DisplaySize.x / 2, io.DisplaySize.y / 2);
		int n = PiePopupSelectMenu(windowCenter, "##piepopup", wheelItems, &artIndexSelected, &prostheticIndexSelected);

		if (loadedIn() && n != -1)
		{
			if (artIndexSelected != -1)
			{
				int artSelectedID = iconIDCalculator(wheelItems[artIndexSelected].realID);
				int tempTestID = getCurrentEquippedIconID(COMBAT_ART_SLOT);
				equipSuccess = attemptEquip(wheelItems[artIndexSelected].realID);
				if (!equipSuccess)
				{
					lastAttemptedEquip = wheelItems[artIndexSelected].realID;
					//printf("ART EQUIP FAILED\n");
				}
				if (equipSuccess && artSelectedID != tempTestID)
				{
					SafeGUISound(0x29, 0x64);

				}

			}
			if (prostheticIndexSelected != -1)
			{
				int prostheticSelectedID = iconIDCalculator(wheelItems[prostheticIndexSelected].realID);

				if (equipSuccess) //if the last equip was successful
				{
					equipSuccess = attemptEquip(wheelItems[prostheticIndexSelected].realID);
					if (!equipSuccess)
					{
						lastAttemptedEquip = wheelItems[prostheticIndexSelected].realID;
						//printf("PROSTHETIC EQUIP FAILED\n");
					}
				}
			}
		}
		else if (loadedIn() && wantHotKeys)
		{
			for (int i = 0; i <= 9; i++) {
				
				if(ImGui::IsKeyPressed(ImGuiKey_0 + i) || ImGui::IsKeyPressed(ImGuiKey_Keypad0 + i)) { 

					int wheelItemIndex = i - 1;
					if (wheelItemIndex < 0)
					{
						wheelItemIndex = 9;
					}
					if (wheelItemIndex < wheelItems.size())
					{
						equipSuccess = attemptEquip(wheelItems[wheelItemIndex].realID);
						start = clock();
						SafeGUISound(0x29, 0x1F4);
						if (!equipSuccess)
						{
							lastAttemptedEquip = wheelItems[wheelItemIndex].realID;
						}

						if (wheelItems[wheelItemIndex].realID < 10000)
						{
							int artSelectedID = iconIDCalculator(wheelItems[wheelItemIndex].realID);
							int tempTestID = getCurrentEquippedIconID(COMBAT_ART_SLOT);

								SafeGUISound(0x29, 0x64);
							
						}
					}
				}
			}

			ImGuiWindowFlags flags = ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBringToFrontOnFocus;
			ImGui::Begin("hotkey image", NULL, flags);
			ImGui::SetWindowPos(ImVec2(io.DisplaySize.x - ImGui::GetWindowWidth(), 0));

			double duration = (std::clock() - start) / (double)CLOCKS_PER_SEC;
			if (duration < 1.5)
			{
				if (alpha < 1)
				{
					alpha += 0.45f;

				}
			}
			else {
				if (alpha > 0)
				{
					alpha -= 0.15f;
				}

			}
			int realImageID = 0;

			if (alpha > 0)
			{
				for (auto it = wheelItems.begin(); it != wheelItems.end(); ++it)
				{
					if (iconIDCalculator(it->realID) == getCurrentEquippedIconID(COMBAT_ART_SLOT))
					{
						ImageInfoStruct* image = &it->image;
						ImGui::Image(image->imageptr, ImVec2(image->width * 0.5, image->height * 0.5), image->uv0, image->uv1, ImVec4(1, 1, 1, alpha));
					}
				}
			}


			ImGui::End();

		}
	}

	


	//the end
	ImGui::Render();
	pContext->OMSetRenderTargets(1, &mainRenderTargetView, NULL);
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
	return oPresent(pSwapChain, SyncInterval, Flags);
}


LRESULT __stdcall WndProc(const HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	if (!ImGui::GetCurrentContext() || !oWndProc) {
		return oWndProc ? CallWindowProc(oWndProc, hWnd, uMsg, wParam, lParam) : DefWindowProc(hWnd, uMsg, wParam, lParam);
	}
	ImGuiIO& io = ImGui::GetIO();
	ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam);
	if (io.WantCaptureMouse)
	{
		return TRUE;
	}

	return CallWindowProc(oWndProc, hWnd, uMsg, wParam, lParam);
}

bool openConfigurator = false;
bool configPopupOpen = false;
std::unordered_map<int, ImageInfoStruct*> reducedImagePool;
bool poolReduced = false;
void WeaponWheelSettings() {

	if (getGameMenuState() == 0x2)
	{
		ImGuiIO& io = ImGui::GetIO();

		ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x / 2, 0), NULL, ImVec2(0.5f, 0.0f));

			ImGuiWindowFlags flags = ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBringToFrontOnFocus;
			//popupOpen = false;
			ImGui::Begin("This should not be visible", NULL, flags);

			if (ImGui::Button("武器轮盘设置 [选择]") || ImGui::IsKeyPressed(ImGuiKey_GamepadBack)) {
				SafeGUISound(0x29, 0x3E8);
				ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x / 2, 0), NULL, ImVec2(0.5f, 0.0f));
				ImGui::OpenPopup("轮盘设置");
				configPopupOpen = true;

			}
			flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove;
			if (ImGui::BeginPopup("轮盘设置", flags))
			{
				const float pixel_ratio = ImGui::GetIO().DisplaySize.y / 900;
				float image_size_modifier = 0.2 * pixel_ratio;
				configPopupOpen = true;
				static int wheelSize = wheelItems.size();
				ImGui::SliderInt("槽位数量", &wheelSize, SLOT_COUNT_MIN, SLOT_COUNT_MAX);
				if (wheelSize > SLOT_COUNT_MAX)
					wheelSize = SLOT_COUNT_MAX;
				if (wheelSize < SLOT_COUNT_MIN)
					wheelSize = SLOT_COUNT_MIN;
				int wheelDifference = wheelSize - wheelItems.size();
				if (wheelDifference > 0)
				{
					for (size_t i = 0; i < wheelDifference; i++) {
						wheelItems.emplace_back("", 5000, ImageInfoStruct());

					}
				}
				else if (wheelDifference < 0)
				{
					for (int i = 0; i > wheelDifference; i--) {
						wheelItems.pop_back();
					}
				}

				for (size_t i = 0; i < wheelItems.size(); i++)
				{
					ImGui::PushID(i);

					ImGui::Text(("槽位 " + std::to_string(i + 1) + "：" + wheelItems[i].getName()).c_str());

					ImageInfoStruct* image = getImageFromRealID(wheelItems[i].realID);

					if (wheelItems[i].realID == 5000 || wheelItems[i].realID == 110000)
					{
						if (ImGui::ImageButton(0, ImVec2(image->width * image_size_modifier, image->height * image_size_modifier), image->uv0, image->uv1)) {
							SafeGUISound(0x29, 0x3E8);
							ImGui::OpenPopup(("slot_modification_popup" + std::to_string(i + 1)).c_str());
						}
					}
					else {
						if (ImGui::ImageButton(image->imageptr, ImVec2(image->width * image_size_modifier, image->height * image_size_modifier), image->uv0, image->uv1)) {
							SafeGUISound(0x29, 0x3E8);
							ImGui::OpenPopup(("slot_modification_popup" + std::to_string(i + 1)).c_str());
						}
					}

					
					ImVec2 baseWinPos = ImGui::GetWindowPos();
					float baseWinWidth = ImGui::GetWindowWidth();
					if (ImGui::BeginPopup(("slot_modification_popup" + std::to_string(i + 1)).c_str()))
					{
						if (!poolReduced)
						{
							// Icons are loaded lazily from local PNG cache on demand.
							// Removed upstream's 80,000 synchronous game calls on one frame.
							poolReduced = true;
						}


						if (ImGui::Button("选择武技...")) {
							SafeGUISound(0x29, 0x3E8);
							ImGui::SetNextWindowPos(ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowWidth(), ImGui::GetWindowPos().y));
							ImGui::OpenPopup(("combat art popup" + std::to_string(i + 1)).c_str());
						}
						if (ImGui::BeginPopup(("combat art popup" + std::to_string(i + 1)).c_str()))
						{
							ImGui::Text("武技列表");

							for (int j = 5000; j < 10000; j+=100) {
								int testIconID = iconIDCalculator(j);
								if (testIconID)
								{
									std::string selectableStr = getNameFromRealID(j);
									if (selectableStr != "")
									{
										ImGui::Separator();


										ImageInfoStruct* image2 = getImageFromRealID(j);
										if (j == 5000 || j == 110000)
										{
											ImGui::Image(0, ImVec2(image2->width * image_size_modifier * 0.5, image2->height * image_size_modifier * 0.5), image2->uv0, image2->uv1);
										}
										else {
											ImGui::Image(image2->imageptr, ImVec2(image2->width * image_size_modifier * 0.5, image2->height * image_size_modifier * 0.5), image2->uv0, image2->uv1);
										}
										ImGui::SameLine();
										ImVec2 text_size2 = ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize(), FLT_MAX, 0.0f, selectableStr.c_str());
										if (ImGui::Selectable(selectableStr.c_str(), 0.0, NULL, ImVec2(NULL, image2->height * image_size_modifier * 0.5))) {
											wheelItems.at(i) = EquipmentStruct("", j, *getImageFromRealID(j));
											SafeGUISound(0x29, 0x3E8);
										}

									}

								}
								else
								{
									//printf("FAILED ICON ID TEST~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
								}

							}

							ImGui::EndPopup();
						}

						ImGui::Text("或");

						if (ImGui::Button("选择忍具...")) {
							SafeGUISound(0x29, 0x3E8);
							ImGui::SetNextWindowPos(ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowWidth(), baseWinPos.y));
							ImGui::OpenPopup(("prosthetic popup" + std::to_string(i + 1)).c_str());
						}
						if (ImGui::BeginPopup(("prosthetic popup" + std::to_string(i + 1)).c_str()))
						{
							ImGui::Text("忍具列表");
							for (int j = 70000; j < 100000; j += 100) {
								int testIconID = iconIDCalculator(j);
								if (testIconID)
								{
									std::string selectableStr = getNameFromRealID(j);
									if (selectableStr != "")
									{
										ImGui::Separator();
										ImageInfoStruct* image2 = getImageFromRealID(j);
										if (j == 5000 || j == 110000)
										{
											ImGui::Image(0, ImVec2(image2->width * image_size_modifier * 0.5, image2->height * image_size_modifier * 0.5), image2->uv0, image2->uv1);
										}
										else {
											ImGui::Image(image2->imageptr, ImVec2(image2->width * image_size_modifier * 0.5, image2->height * image_size_modifier * 0.5), image2->uv0, image2->uv1);
										}
										ImGui::SameLine();
										ImVec2 text_size2 = ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize(), FLT_MAX, 0.0f, selectableStr.c_str());
										if (ImGui::Selectable(selectableStr.c_str(), 0.0, NULL, ImVec2(NULL, image2->height * image_size_modifier * 0.5))) {
											wheelItems.at(i) = EquipmentStruct("", j, *getImageFromRealID(j));
											SafeGUISound(0x29, 0x3E8);
										}
									}

								}
							}

							ImGui::EndPopup();
						}

						ImGui::EndPopup();
					}

					ImGui::Separator();
					ImGui::PopID();

				}

				if (ImGui::Button("高级设置")) {
					SafeGUISound(0x29, 0x3E8);
					ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x / 2, 0), NULL, ImVec2(0.5f, 0.0f));

					ImGui::OpenPopup("高级设置");
					configPopupOpen = true;
				}

				if (ImGui::BeginPopup("高级设置", flags))
				{
					ImGui::Text("高级设置");
					ImGui::Checkbox("打开轮盘时减慢时间", &wantTimeSlow);
					ImGui::Checkbox("启用快捷键", &wantHotKeys);
					ImGui::Text("运行模式：");
					ImGui::RadioButton("原版模式", &operatingMode, 0);
					ImGui::RadioButton("即时切换", &operatingMode, 1);
					ImGui::TextWrapped("即时切换会移除输入缓冲覆盖保护。练习熟练后动作非常帅气，但可能出现不稳定情况，实用性不算高；追求沉浸感推荐使用原版模式。");
					ImGui::EndPopup();
				}

				if (ImGui::Button("关闭选项")) {
					SafeGUISound(0x29, 0x3E8);
					ImGui::CloseCurrentPopup();
				}


				ImGui::EndPopup();
			}
			else {
				configPopupOpen = false;
			}

			ImGui::End();

			if (wheelItems != fileItems)
			{
				std::ofstream out;
				out.open(ResPathUtil::Res("WeaponWheelResources/wheelItems.txt"));
				for (size_t i = 0; i < wheelItems.size(); i++)
				{
					out << wheelItems[i].realID << std::endl;

				}
				out.close();
				fileItems.clear();
				for (size_t i = 0; i < wheelItems.size(); i++)
					fileItems.push_back(wheelItems[i]);
			}

			if ((wantTimeSlow != fileTimeSlow) ||( wantHotKeys != fileHotKeys) || (operatingMode != fileOperatingMode))
			{
				std::ofstream out;
				out.open(ResPathUtil::Res("WeaponWheelResources/settings.txt"));
				out << wantTimeSlow << std::endl << wantHotKeys << std::endl << operatingMode << std::endl;
				fileTimeSlow = wantTimeSlow;
				out.close();
			}
	}

	else
	{
		openConfigurator = false;
		poolReduced = false;
	}
}