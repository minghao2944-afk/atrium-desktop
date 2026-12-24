# Kuwo Music support (local fork change)

Kuwo Music does not register a Windows media session, so Atrium reads its
main window title ("酷我音乐 <song> -<artist>-") to show the track in the
now-playing card, infers play/pause from its audio session peak, and uses
system media keys for transport controls. No cover art or progress is
available from Kuwo.

Build trigger: enable Kuwo support build.
