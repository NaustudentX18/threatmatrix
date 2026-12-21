/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "eapol_quality.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace model {
namespace {

std::string lower(std::string value) {
    for (auto& ch : value) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return value;
}

} // namespace

EapolQuality assess_eapol_quality(const std::string& tshark_msgnr_output) {
    EapolQuality quality;
    const std::string lowered_all = lower(tshark_msgnr_output);
    quality.has_pmkid = lowered_all.find("pmkid") != std::string::npos;

    std::istringstream lines(tshark_msgnr_output);
    std::string line;
    while (std::getline(lines, line)) {
        const std::string lowered = lower(line);
        if (!lowered.empty()) {
            ++quality.total_eapol;
        }
        // Accept "1", "M1", or a whitespace-separated field line whose
        // message number is 1..4. Ignore hex key-info values.
        std::istringstream tokens(lowered);
        std::string token;
        while (tokens >> token) {
            if (token.size() == 2 && token[0] == 'm' && token[1] >= '1' && token[1] <= '4') {
                token = token.substr(1);
            }
            if (token.size() == 1 && token[0] >= '1' && token[0] <= '4') {
                switch (token[0]) {
                case '1':
                    ++quality.m1;
                    break;
                case '2':
                    ++quality.m2;
                    break;
                case '3':
                    ++quality.m3;
                    break;
                case '4':
                    ++quality.m4;
                    break;
                }
                break;
            }
        }
    }

    const bool full = quality.m1 > 0 && quality.m2 > 0 && quality.m3 > 0 && quality.m4 > 0;
    const bool partial = (quality.m1 > 0 && quality.m2 > 0) || (quality.m2 > 0 && quality.m3 > 0) ||
                         (quality.m3 > 0 && quality.m4 > 0);
    if (quality.has_pmkid) {
        quality.grade = "pmkid";
        quality.label = "PMKID present (crackable without handshake)";
    }
    else if (full) {
        quality.grade = "full";
        quality.label = "Full 4-way handshake (M1-M4)";
    }
    else if (partial) {
        quality.grade = "partial";
        quality.label = "Partial handshake (needs more EAPOL messages)";
    }
    else if (quality.total_eapol > 0) {
        quality.grade = "weak";
        quality.label = "Weak: EAPOL frames without a usable handshake";
    }
    else {
        quality.grade = "none";
        quality.label = "No EAPOL frames found";
    }
    return quality;
}

} // namespace model
