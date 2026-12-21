/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace model {

// Quality assessment of a WPA capture from the message numbers of its EAPOL
// frames (M1..M4). Pure parser over `tshark ... -e eapol.keydes.msgnr`
// output; used to tell the operator whether a capture is crackable before
// exporting it for hashcat.
struct EapolQuality {
    int m1{0};
    int m2{0};
    int m3{0};
    int m4{0};
    int total_eapol{0};
    bool has_pmkid{false};
    // "none", "weak", "partial", "full", "pmkid"
    std::string grade;
    std::string label;
};

EapolQuality assess_eapol_quality(const std::string& tshark_msgnr_output);

} // namespace model
