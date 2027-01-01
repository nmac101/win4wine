# As a part of YesterDesk

This fork of [win4wine](https://github.com/win4wine/win4wine) is a submodule of
[YesterDesk](https://github.com/nmac101/yesterdesk), whose package brings the Windows 2000,
XP, 7 and ReactOS desktops beside that of Windows 98. The branch `yesterdesk` starts at a
release of win4wine, and adds this folder and a few patches for Wine.

`package/build.sh DOWNLOADS OUT` puts the programs in `OUT`: builds checked against
`SHA256SUMS`, and `bin/win4wine-{setup,session,wine}`, which are those of the NixOS
package (`nix/`). The bridge and `w4w` are those of win4wine's release. Wine is this
fork's own, on its page of releases with the source it was built from.

For a new release of win4wine, or a new patch: merge its tag, build Wine on Debian 13 as
`.github/workflows/wine.yml` does (`WIN4WINE_RELEASE=1 wine/build.sh`), package it with
`scripts/wine-package.sh vX.Y.Z-yesterdesk.N`, attach its files to a release of that name
here, and put the sums in `SHA256SUMS` and the numbers in `build.sh`.

Not in it: the logon screens (YesterDesk has one), Wayland, and what needs changes to the
system (User Accounts, folder sharing, updates in win4wine Settings).
