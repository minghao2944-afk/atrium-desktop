#include "shell/kuwo_music.h"

#include "win32_path.h"

#include <windows.h>

#include <array>
#include <iterator>
#include <utility>

namespace atrium {

namespace {

struct KuwoWindow {
    HWND window = nullptr;
    KuwoTrack track;
};

BOOL CALLBACK FindKuwoWindow(HWND window, LPARAM param)
{
    auto* found = reinterpret_cast<KuwoWindow*>(param);
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    if (!pid || ExeStemFolded(ProcessImagePath(pid)) != L"kwmusic")
        return TRUE;
    wchar_t buf[512] = {};
    const int len = GetWindowTextW(window, buf, int(std::size(buf)));
    if (len <= 0)
        return TRUE;
    KuwoTrack track = ParseKuwoWindowTitle(std::wstring(buf, size_t(len)));
    if (track.empty()) {
        // The main window without a track yet: remember it for activation, keep looking for a track.
        if (!found->window)
            found->window = window;
        return TRUE;
    }
    found->window = window;
    found->track = std::move(track);
    return FALSE;
}

KuwoWindow FindKuwo()
{
    KuwoWindow found;
    EnumWindows(FindKuwoWindow, reinterpret_cast<LPARAM>(&found));
    return found;
}

bool SendMediaKey(WORD key)
{
    std::array<INPUT, 2> in{};
    in[0].type = in[1].type = INPUT_KEYBOARD;
    in[0].ki.wVk = in[1].ki.wVk = key;
    in[1].ki.dwFlags = KEYEVENTF_KEYUP;
    return SendInput(UINT(in.size()), in.data(), sizeof(INPUT)) == in.size();
}

} // namespace

KuwoProbe ProbeKuwoMusic()
{
    const KuwoWindow found = FindKuwo();
    return {!found.track.empty(), found.track};
}

bool KuwoMediaCommand(int command)
{
    if (!FindKuwo().window)
        return false;
    switch (command) {
    case 0: return SendMediaKey(VK_MEDIA_PLAY_PAUSE);
    case 1: return SendMediaKey(VK_MEDIA_NEXT_TRACK);
    case 2: return SendMediaKey(VK_MEDIA_PREV_TRACK);
    default: return false;
    }
}

bool ActivateKuwoMusic()
{
    const KuwoWindow found = FindKuwo();
    if (!found.window)
        return false;
    ShowWindowAsync(found.window, SW_RESTORE);
    return SetForegroundWindow(found.window) != FALSE;
}

} // namespace atrium
