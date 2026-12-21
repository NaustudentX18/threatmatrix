/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace platform {

// Candidate wordlist paths, in priority order. The cracking module uses the
// first one that exists and is a regular file:
//   1. $THREATMATRIX_WORDLIST (explicit override)
//   2. <data root>/wordlists/rockyou.txt (the auto-downloaded list)
//   3. /usr/share/wordlists/rockyou.txt.gz (Kali-style package location)
//   4. /usr/share/wordlists/rockyou.txt
// Returns empty when none exists.
std::string find_wordlist();

// True when a wordlist is available for cracking.
bool wordlist_available();

// Best-effort download of the rockyou.txt list into <data root>/wordlists/.
// Runs curl with a bounded timeout; returns the final path on success, empty
// on failure (no network, no curl, disk full). The file is written atomically
// via a .part rename so a half-downloaded list is never used.
std::string download_wordlist();

} // namespace platform
