#include "stdafx.h"
#include "ConfigWindow.h"
#include "CommonWindow.h"
#include "resource.h"
#include <windowsx.h>
#include "../JiYuTrainer/AppPublic.h"
#include "../JiYuTrainer/StringHlp.h"

extern JTApp* currentApp;
extern Logger* currentLogger;
extern int screenWidth, screenHeight;

SettingHlp* currentSettings;

static std::wstring HotkeyKeyName(int vk)
{
	if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::wstring(1, (wchar_t)vk);
	if (vk >= 112 && vk <= 123) return L"F" + std::to_wstring(vk - 111);
	switch (vk) {
	case 8: return L"Backspace";
	case 9: return L"Tab";
	case 13: return L"Enter";
	case 32: return L"Space";
	case 33: return L"PageUp";
	case 34: return L"PageDown";
	case 35: return L"End";
	case 36: return L"Home";
	case 37: return L"Left";
	case 38: return L"Up";
	case 39: return L"Right";
	case 40: return L"Down";
	case 45: return L"Insert";
	case 46: return L"Delete";
	case 186: return L";";
	case 187: return L"=";
	case 188: return L",";
	case 189: return L"-";
	case 190: return L".";
	case 191: return L"/";
	case 192: return L"`";
	case 219: return L"[";
	case 220: return L"\\";
	case 221: return L"]";
	case 222: return L"'";
	}
	return L"Key" + std::to_wstring(vk);
}

static std::wstring HotkeyText(int code)
{
	if (!code) return L"点击设置";
	int mods = (code >> 8) & 255;
	std::wstring text;
	if (mods & 2) text += L"Ctrl + ";
	if (mods & 4) text += L"Alt + ";
	if (mods & 1) text += L"Shift + ";
	return text + HotkeyKeyName(code & 255);
}

class SettingsWindow : public CommonWindow, public sciter::host<SettingsWindow>
{
public:
	SettingsWindow(HWND parentHWnd);
	~SettingsWindow();

	bool on_event(HELEMENT he, HELEMENT target, BEHAVIOR_EVENTS type, UINT_PTR reason) override;
	LRESULT onWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, BOOL* handled) override;

	sciter::value closeSettings();

	BEGIN_FUNCTION_MAP
		FUNCTION_0("closeSettings", closeSettings);
	END_FUNCTION_MAP

protected:
	bool onLoadHtml(LPCBYTE pData, DWORD len) override { return load_html(pData, len); }

private:
	sciter::dom::element root;
	bool loadingSettings = false;
	sciter::dom::element Get(const wchar_t* id) { return sciter::dom::element(root.get_element_by_id(id)); }
	void InitSettings();
	void SaveSettings();
	void SetPage(bool debug);
};

SettingsWindow::SettingsWindow(HWND parentHWnd)
	: CommonWindow(parentHWnd, 780, 640, L"sciter-jytrainer-settings-window", L"软件高级参数配置", IDR_HTML_CONFIG)
{
	if (!_hWnd) return;

	// The settings page draws its own masthead instead of a system caption.
	SetWindowLongPtr(_hWnd, GWLP_USERDATA, (LONG_PTR)this);
	LONG_PTR style = GetWindowLongPtr(_hWnd, GWL_STYLE);
	style &= ~(WS_OVERLAPPEDWINDOW | WS_CAPTION | WS_THICKFRAME);
	style |= WS_POPUP;
	SetWindowLongPtr(_hWnd, GWL_STYLE, style);
	SetWindowPos(_hWnd, NULL, 0, 0, 780, 640, SWP_NOMOVE | SWP_NOZORDER | SWP_FRAMECHANGED);

	setup_callback();
	init();
	Show();
}

SettingsWindow::~SettingsWindow()
{
}

sciter::value SettingsWindow::closeSettings()
{
	Close();
	return sciter::value();
}

LRESULT SettingsWindow::onWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, BOOL* handled)
{
	if (message == WM_GETMINMAXINFO) {
		MINMAXINFO* info = (MINMAXINFO*)lParam;
		info->ptMinTrackSize = { 780, 640 };
		info->ptMaxTrackSize = { 780, 640 };
		*handled = TRUE;
		return 0;
	}
	if (message == WM_NCHITTEST) {
		POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
		ScreenToClient(hWnd, &pt);
		if (pt.y >= 0 && pt.y < 61 && pt.x < 560) {
			*handled = TRUE;
			return HTCAPTION;
		}
	}
	return 0;
}

bool SettingsWindow::on_event(HELEMENT he, HELEMENT target, BEHAVIOR_EVENTS type, UINT_PTR reason)
{
	sciter::dom::element ele(he);
	if (type == DOCUMENT_COMPLETE) {
		root = get_root();
		InitSettings();
		return false;
	}

	std::wstring id = ele.get_attribute("id");
	if (type == HYPERLINK_CLICK) {
		if (id == L"btn_save") { SaveSettings(); return true; }
		if (id == L"btn_cancel" || id == L"btn_close") { Close(); return true; }
		if (id == L"tab_advanced") { SetPage(false); return true; }
		if (id == L"tab_debug") { SetPage(true); return true; }
	}
	else if (type == BUTTON_STATE_CHANGED) {
		if (loadingSettings) return false;
		if (id == L"check_disable_driver") {
			sciter::dom::element selfProtect = root.get_element_by_id(L"check_self_protect");
			if (ele.get_value().get(false))
				selfProtect.set_state(STATE_DISABLED, 0, true);
			else
				selfProtect.set_state(0, STATE_DISABLED, true);
		}
		else if (id == L"check_enable_controller" && currentApp->GetTrainerWorker()) {
			if (ele.get_value().get(false))
				currentApp->GetTrainerWorker()->Start();
			else
				currentApp->GetTrainerWorker()->Stop();
		}
	}
	return false;
}

void SettingsWindow::SetPage(bool debug)
{
	Get(L"page_advanced").set_attribute("class", debug ? L"page" : L"page active");
	Get(L"page_debug").set_attribute("class", debug ? L"page active" : L"page");
	Get(L"tab_advanced").set_attribute("class", debug ? L"tab" : L"tab active");
	Get(L"tab_debug").set_attribute("class", debug ? L"tab active" : L"tab");
	Get(L"eyebrow-side").set_text(debug ? L"SIDE B" : L"SIDE A");
}

void SettingsWindow::InitSettings()
{
	loadingSettings = true;
	auto check = [&](const wchar_t* id, LPCWSTR key, bool defaultValue) {
		Get(id).set_value(sciter::value(currentSettings->GetSettingBool(key, defaultValue)));
	};

	if (SysHlp::Is64BitOS()) {
		Get(L"check_disable_driver").set_value(sciter::value(true));
		Get(L"check_self_protect").set_value(sciter::value(false));
		Get(L"check_disable_driver").set_state(STATE_DISABLED, 0, true);
		Get(L"check_self_protect").set_state(STATE_DISABLED, 0, true);
	}
	else {
		check(L"check_disable_driver", L"DisableDriver", false);
		check(L"check_self_protect", L"SelfProtect", true);
		if (Get(L"check_disable_driver").get_value().get(false))
			Get(L"check_self_protect").set_state(STATE_DISABLED, 0, true);
	}

	check(L"check_auto_force_kill", L"AutoForceKill", false);
	check(L"check_auto_include_full", L"AutoIncludeFullWindow", false);
	check(L"check_hide_virus_window", L"DoNotShowVirusWindow", true);
	check(L"check_hide_tray", L"DoNotShowTrayIcon", false);
	check(L"check_always_check_update", L"AlwaysCheckUpdate", false);
	check(L"check_force_install_cwd", L"ForceInstallInCurrentDir", false);
	check(L"check_force_disable_watchdog", L"ForceDisableWatchDog", false);
	check(L"check_inject_master", L"InjectMasterHelper", false);
	check(L"check_inject_proc64", L"InjectProcHelper64", false);

	sciter::dom::element enableController = Get(L"check_enable_controller");
	if (currentApp->GetTrainerWorker())
		enableController.set_value(sciter::value(currentApp->GetTrainerWorker()->Running()));
	else {
		enableController.set_value(sciter::value(true));
		enableController.set_state(STATE_DISABLED, 0, true);
	}

	int hotKeyFakeFull = currentSettings->GetSettingInt(L"HotKeyFakeFull", 1606);
	Get(L"hotkey_fk").set_text(HotkeyText(hotKeyFakeFull).c_str());
	Get(L"hotkey_fk_value").set_value(sciter::value(std::to_wstring(hotKeyFakeFull).c_str()));
	int hotKeyShowHide = currentSettings->GetSettingInt(L"HotKeyShowHide", 1604);
	Get(L"hotkey_showhide").set_text(HotkeyText(hotKeyShowHide).c_str());
	Get(L"hotkey_showhide_value").set_value(sciter::value(std::to_wstring(hotKeyShowHide).c_str()));

	std::wstring* killProcess = currentSettings->GetSettingStrPtr(L"KillProcess", L"NtTerminateProcess");
	Get(L"radio_kill_tp").set_value(sciter::value(StrEqual(killProcess->c_str(), L"TerminateProcess")));
	Get(L"radio_kill_ntp").set_value(sciter::value(StrEqual(killProcess->c_str(), L"NtTerminateProcess")));
	Get(L"radio_kill_kernel").set_value(sciter::value(StrEqual(killProcess->c_str(), L"KernelMode")));
	FreeStringPtr(killProcess);

	std::wstring* ckInterval = currentSettings->GetSettingStrPtr(L"CKInterval", L"3100");
	int ckValue = _wtoi(ckInterval->c_str());
	if (ckValue < 1000 || ckValue > 10000) ckValue = 3100;
	Get(L"input_ck_interval").set_value(sciter::value(std::to_wstring(ckValue).c_str()));
	FreeStringPtr(ckInterval);

	std::wstring* injectMode = currentSettings->GetSettingStrPtr(L"InjectMode", L"RemoteThread");
	Get(L"select_inject_mode").set_value(sciter::value(injectMode->c_str()));
	FreeStringPtr(injectMode);
	loadingSettings = false;
}

void SettingsWindow::SaveSettings()
{
	auto isChecked = [&](const wchar_t* id) -> bool { return Get(id).get_value().get(false); };

	if (isChecked(L"radio_kill_tp"))
		currentSettings->SetSettingStr(L"KillProcess", L"TerminateProcess");
	else if (isChecked(L"radio_kill_ntp"))
		currentSettings->SetSettingStr(L"KillProcess", L"NtTerminateProcess");
	else if (isChecked(L"radio_kill_kernel"))
		currentSettings->SetSettingStr(L"KillProcess", L"KernelMode");

	if (!SysHlp::Is64BitOS()) {
		currentSettings->SetSettingBool(L"DisableDriver", isChecked(L"check_disable_driver"));
		currentSettings->SetSettingBool(L"SelfProtect", isChecked(L"check_self_protect"));
	}

	currentSettings->SetSettingBool(L"AutoIncludeFullWindow", isChecked(L"check_auto_include_full"));
	currentSettings->SetSettingBool(L"AutoForceKill", isChecked(L"check_auto_force_kill"));
	currentSettings->SetSettingBool(L"DoNotShowVirusWindow", isChecked(L"check_hide_virus_window"));
	currentSettings->SetSettingBool(L"DoNotShowTrayIcon", isChecked(L"check_hide_tray"));
	currentSettings->SetSettingBool(L"AlwaysCheckUpdate", isChecked(L"check_always_check_update"));
	currentSettings->SetSettingBool(L"ForceInstallInCurrentDir", isChecked(L"check_force_install_cwd"));
	currentSettings->SetSettingBool(L"ForceDisableWatchDog", isChecked(L"check_force_disable_watchdog"));
	currentSettings->SetSettingBool(L"InjectMasterHelper", isChecked(L"check_inject_master"));
	currentSettings->SetSettingBool(L"InjectProcHelper64", isChecked(L"check_inject_proc64"));

	std::wstring hotkeyFakeFull = Get(L"hotkey_fk_value").get_value().to_string();
	std::wstring hotkeyShowHide = Get(L"hotkey_showhide_value").get_value().to_string();
	currentSettings->SetSettingInt(L"HotKeyFakeFull", _wtoi(hotkeyFakeFull.c_str()));
	currentSettings->SetSettingInt(L"HotKeyShowHide", _wtoi(hotkeyShowHide.c_str()));

	std::wstring ckInterval = Get(L"input_ck_interval").get_value().to_string();
	int ckValue = _wtoi(ckInterval.c_str());
	if (ckValue < 1000 || ckValue > 10000) ckInterval = L"3100";
	currentSettings->SetSettingStr(L"CKInterval", ckInterval.c_str());

	std::wstring injectMode = Get(L"select_inject_mode").get_value().to_string();
	if (injectMode == L"RemoteThread") currentSettings->SetSettingStr(L"InjectMode", L"RemoteThread");
	else if (injectMode == L"HookDllStub") currentSettings->SetSettingStr(L"InjectMode", L"HookDllStub");

	auto worker = currentApp->GetTrainerWorker();
	if (worker) worker->InitSettings();
	else MessageBox(NULL, L"设置保存成功，请重启软件", L"提示", MB_OK);
	Close();
}

VOID ShowMoreSettings(HWND hWndMain)
{
	currentLogger = currentApp->GetLogger();
	currentSettings = currentApp->GetSettings();
	screenWidth = GetSystemMetrics(SM_CXSCREEN);
	screenHeight = GetSystemMetrics(SM_CYSCREEN);

	bool ownsParent = hWndMain && hWndMain != GetDesktopWindow();
	if (ownsParent) EnableWindow(hWndMain, FALSE);

	SettingsWindow settingsWindow(hWndMain);
	if (settingsWindow.isValid()) {
		MSG msg;
		while (IsWindow(settingsWindow.get_hwnd()) && GetMessage(&msg, NULL, 0, 0)) {
			// Keep the native dialog's Esc-to-cancel behaviour without relying on the page script.
			if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
				settingsWindow.Close();
				continue;
			}
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	if (ownsParent) {
		EnableWindow(hWndMain, TRUE);
		SetForegroundWindow(hWndMain);
	}
}
