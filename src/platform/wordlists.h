/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace platform {

// Candidate wordlist paths, in priority order. The cracking module uses the
// first plain-text list that exists and is a regular file:
//   1. $THREATMATRIX_WORDLIST (explicit override)
//   2. <data root>/wordlists/rockyou.txt (System > Download wordlist)
//   3. /usr/share/wordlists/rockyou.txt
// Compressed .gz files are not returned: aircrack-ng needs plain text.
// Returns empty when none exists.
std::string find_wordlist();

// True when a wordlist is available for cracking.
bool wordlist_available();

} // namespace platform
