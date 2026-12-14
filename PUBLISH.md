# Application Store Publish Record

Keep this file in the application project root. Update it when package
metadata, listing copy, assets, privacy choices, or submission status changes.

Portal: <https://dev.cardputer.cc/#/upload>

## Package

- Debian package path: `dist/threatmatrix_0.1.0_rev1_arm64.deb`
- Package: `threatmatrix`
- Version: `0.1.0-rev1`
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
- Description: see `store.description` in `app-builder.json` (must be re-reviewed once modules exist; it currently states that no radio modules are implemented)
- Categories (maximum 6): `Security`, `System Tools`

## Assets

- 256 x 256 source icon: `assets/images/threatmatrix.png`
- Icon packaged in `.deb`: `/usr/share/APPLaunch/share/images/threatmatrix.png`
- Screenshot 1 (320 x 170): TODO — `screenshot/app-simulator-dark-darwin.png` is a desktop-simulator capture with window chrome and is NOT a valid store screenshot
- Screenshot 2 (320 x 170): TODO — same problem as screenshot 1
- Screenshot 3 (320 x 170): TODO
- Screenshot 4 (320 x 170): TODO
- Optional screenshot 5 (portal supports up to 6): TODO
- Optional screenshot 6 (portal supports up to 6): TODO

## Blocking items before any submission

- [ ] `store.share_code` in `app-builder.json` is still `TODO`; it must be a
      4-character alphanumeric code that is unique across the store. It cannot
      be rotated after first publish, so choose it at submission time.
- [ ] Four clean 320 x 170 screenshots captured from the device framebuffer
      (no emulator chrome, no padding), covering distinct screens.
- [ ] Listing copy re-reviewed: it must describe what the shipped build
      actually does. A build with no implemented modules must not be
      submitted with feature claims.
- [ ] Store review risk accepted: active wireless-attack modules may be
      rejected by Application Store review. The `.deb` + GitHub release path
      does not depend on store approval.

## Preflight

- [ ] `.deb` exists and can be parsed.
- [ ] Control fields contain Package, Version, Architecture, and Maintainer.
- [ ] Architecture is appropriate for the package (`arm64` for native binaries).
- [ ] APPLaunch `.desktop`, executable, and PNG icon exist inside the package.
- [ ] Package name ownership and update version are valid.
- [ ] Listing copy and categories have been reviewed.
- [ ] Four clean 320 x 170 baseline screenshots exist.
- [ ] No credentials, tokens, or private server details are embedded.
- [ ] The user explicitly approved external submission.

## Submission Result

- Status: `not submitted`
- Submitted at: TODO
- Portal message: TODO
- Actions URL: TODO
- Tracking or pull-request URL: TODO
