// Kuwo Music (酷我音乐) registers no GSMTC media session, so the now-playing card cannot see it
// through Windows. What it does show is the track in its main window's title, scrolling when long:
// "酷我音乐 <title> -<artist>-", rotated by however far the marquee has scrolled (the prefix may be
// split across the ends). The sound comes from a separate KwService process, whose WASAPI peak tells
// playing from paused. This header holds the pure title parsing; kuwo_music.cpp does the Win32 probing.
#pragma once

#include <string>
#include <string_view>

namespace atrium {

struct KuwoTrack {
    std::wstring title, artist;
    bool empty() const { return title.empty(); }
};

namespace kuwo_detail {

inline std::wstring_view Trim(std::wstring_view s)
{
    const auto notSpace = [](wchar_t c) { return c != L' ' && c != L'\t'; };
    while (!s.empty() && !notSpace(s.front()))
        s.remove_prefix(1);
    while (!s.empty() && !notSpace(s.back()))
        s.remove_suffix(1);
    return s;
}

} // namespace kuwo_detail

// The track a Kuwo window title names; empty when it names none (idle, or not Kuwo's title shape).
inline KuwoTrack ParseKuwoWindowTitle(std::wstring title)
{
    constexpr std::wstring_view kBrand = L"酷我音乐";
    // Un-rotate the marquee: the brand starts the un-scrolled title, wherever it now sits. A split
    // brand ("…酷" + "我音乐…") is rejoined by rotating one character at a time until it appears.
    for (size_t spin = 0; spin < kBrand.size() && title.find(kBrand) == std::wstring::npos && !title.empty(); ++spin)
        title = title.substr(1) + title.front();
    const size_t brand = title.find(kBrand);
    if (brand == std::wstring::npos)
        return {};
    title = title.substr(brand) + title.substr(0, brand);
    std::wstring_view rest = kuwo_detail::Trim(std::wstring_view(title).substr(kBrand.size()));
    // The marquee wraps with a trailing dash; a still title may end with the brand instead, handled
    // above by rotation leaving it at the front only when the track came first.
    while (!rest.empty() && (rest.back() == L'-' || rest.back() == L' '))
        rest.remove_suffix(1);
    if (rest.empty())
        return {};
    KuwoTrack track;
    // "<title> -<artist>": the first spaced dash separates; titles keep their own dashes.
    const size_t sep = rest.find(L" -");
    if (sep == std::wstring_view::npos) {
        track.title = std::wstring(kuwo_detail::Trim(rest));
        return track;
    }
    track.title = std::wstring(kuwo_detail::Trim(rest.substr(0, sep)));
    track.artist = std::wstring(kuwo_detail::Trim(rest.substr(sep + 2)));
    if (track.title.empty())
        return {};
    return track;
}

// Whether a Kuwo window title is a track title at all (the idle window is just the brand).
inline bool KuwoTitleHasTrack(const std::wstring& title) { return !ParseKuwoWindowTitle(title).empty(); }

struct KuwoProbe {
    bool running = false; // a kwmusic window with a track in its title
    KuwoTrack track;
};

// The running Kuwo's track from its window title; not running when no such window exists.
KuwoProbe ProbeKuwoMusic();
// Play/pause, next, previous through the media keys Kuwo answers; false when it is not running.
bool KuwoMediaCommand(int command); // 0 play/pause, 1 next, 2 previous
// Bring Kuwo's main window to the front; false when it is not running.
bool ActivateKuwoMusic();

} // namespace atrium
