# As a part of Memphix

This fork of [win4wine](https://github.com/win4wine/win4wine) is a submodule of
[Memphix](https://github.com/nmac101/memphix), whose package brings the Windows 2000,
XP, 7 and ReactOS desktops beside that of Windows 98. The branch `memphix` starts at a
release of win4wine and adds this folder.

`package/build.sh DOWNLOADS OUT` puts the programs in `OUT`: the release's own builds,
checked against `SHA256SUMS`, and `bin/win4wine-{setup,session,wine}`, which are those
of the NixOS package (`nix/`). The source of the release's Wine is
`win4wine-wine-VERSION-source.tar.xz` beside it, on win4wine's page of releases.

For a new release: merge its tag, and take the three `linux-amd64` lines of its
`SHA256SUMS` and its number in `build.sh`.

Not in it: the logon screens (Memphix has one), Wayland, and what needs changes to the
system (User Accounts, folder sharing, updates in win4wine Settings).
