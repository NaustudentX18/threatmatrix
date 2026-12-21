# Application Store Publish Record

Keep this file in the application project root. Update it when package
metadata, listing copy, assets, privacy choices, or submission status changes.

Portal: <https://dev.cardputer.cc/#/upload>

## Package

- Debian package path: `dist/threatmatrix_0.2.0_rev1_arm64.deb`
- Package: `threatmatrix`
- Version: `0.2.0-rev1`
- Architecture: `arm64`
- Maintainer: `NaustudentX18 <naustudentx18@users.noreply.github.com>`
- APPLaunch desktop path: `/usr/share/APPLaunch/applications/threatmatrix.desktop`
- Executable path: `/usr/bin/threatmatrix`

## Source and Ownership

- Public source repository: <https://github.com/NaustudentX18/threatmatrix>
- Expected GitHub uploader/owner: `NaustudentX18`
- Hide uploader email: `true`

## Listing

- Application name: Threat Matrix
- One-line summary (maximum 80 characters): Portable Wi-Fi, Bluetooth and RF security auditing for Cardputer Zero
- Description: see `store.description` in `app-builder.json` (updated 2026-12-21 to match the 0.2.0 module surface)
- Categories (maximum 6): `Security`, `System Tools`
- Share code: `TRMX` (4 letters/digits, unique against the packages repo at submission time)

## Assets

- 256 x 256 source icon: `assets/images/threatmatrix.png`
- Icon packaged in `.deb`: `/usr/share/APPLaunch/share/images/threatmatrix.png`
- Screenshot 1 (320 x 170): `screenshot/device-root.png` (device framebuffer, 2026-12-21)
- Screenshot 2 (320 x 170): `screenshot/device-wifi-scan.png` (device framebuffer, 2026-12-21)
- Screenshot 3 (320 x 170): `screenshot/device-ble-scan.png` (device framebuffer, 2026-12-21)
- Screenshot 4 (320 x 170): `screenshot/device-radio-test.png` (device framebuffer, 2026-12-21)
- Optional screenshot 5 (portal supports up to 6): TODO
- Optional screenshot 6 (portal supports up to 6): TODO

## Blocking items before any submission

- [x] `store.share_code` set to `TRMX` (4-character alphanumeric, checked free
      in `CardputerZero/packages` before submission).
- [x] Four clean 320 x 170 screenshots captured from the device framebuffer
      (no emulator chrome, no padding), covering distinct screens, 2026-12-21.
- [x] Listing copy re-reviewed 2026-12-21 against the shipped build; it
      describes implemented and gated modules and known gaps.
- [x] Store review risk accepted: active wireless-attack modules may be
      rejected by Application Store review. The `.deb` + GitHub release path
      does not depend on store approval.

## Preflight

- [x] `.deb` exists and can be parsed.
- [x] Control fields contain Package, Version, Architecture, and Maintainer.
- [x] Architecture is appropriate for the package (`arm64` for native binaries).
- [x] APPLaunch `.desktop`, executable, and PNG icon exist inside the package.
- [x] Package name ownership and update version are valid.
- [x] Listing copy and categories have been reviewed.
- [x] Four clean 320 x 170 baseline screenshots exist.
- [x] No credentials, tokens, or private server details are embedded.
- [x] The user explicitly approved external submission.
- [x] Strict `prepublish_check.py` passed on the final package.
- [x] `dist/threatmatrix_0.2.0_rev1_arm64.deb` sha256 `14df0216124aba34bf33fa721ab51ddc8495221d0dc0376d9c3c4b70bed40945` (2,601,508 B).

## Submission Result

- Status: `submitted — validate CI passed, awaiting maintainer review`
- Submitted at: 2026-12-21T22:30:52Z (UTC)
- CI validation: `validate` check passed (17s) at 2026-12-21T22:31Z; PR mergeable.
- Portal message: "You don't have write access to CardputerZero/packages. Forking to your account... done. Uploading .deb to NaustudentX18/packages release 'czdev-buffer'... done. Creating pull request... done."
- Actions URL: https://github.com/CardputerZero/packages/actions/runs/50801099431
- Tracking or pull-request URL: https://github.com/CardputerZero/packages/pull/1852
- Note: first release of a new package requires maintainer review; the store
  asks for a short real-device video in the PR comments before merging.
