/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "wardrive_format.h"

#include <cstdio>
#include <sstream>

namespace model {
namespace {

std::string csv_quote(const std::string& value) {
    std::string out = "\"";
    for (char ch : value) {
        out += (ch == '"') ? std::string("\"\"") : std::string(1, ch);
    }
    out += "\"";
    return out;
}

std::string xml_escape(const std::string& value) {
    std::string out;
    for (char ch : value) {
        switch (ch) {
        case '&':
            out += "&amp;";
            break;
        case '<':
            out += "&lt;";
            break;
        case '>':
            out += "&gt;";
            break;
        case '"':
            out += "&quot;";
            break;
        case '\'':
            out += "&apos;";
            break;
        default:
            out += ch;
            break;
        }
    }
    return out;
}

std::string fixed(double value, int decimals) {
    char buffer[48]{};
    std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
    return buffer;
}

} // namespace

std::string
format_wigle_csv(const std::vector<ApInfo>& aps, const GpsFix& fix, const std::string& timestamp) {
    if (!fix.valid) {
        return {};
    }
    std::ostringstream out;
    out << "WigleWifi-1.4,appRelease=0.2.0,model=CardputerZero,release=Debian,"
           "device=CPZ,display=320x170,board=CM0,brand=M5Stack,subBrand=CardputerZero,manufacturer=M5Stack\n";
    out << "MAC,SSID,AuthMode,FirstSeen,Channel,RSSI,CurrentLatitude,CurrentLongitude,"
           "AltitudeMeters,AccuracyMeters,Type\n";
    for (const auto& ap : aps) {
        out << csv_quote(ap.bssid) << "," << csv_quote(ap.ssid) << "," << csv_quote(ap.security) << ","
            << csv_quote(timestamp) << "," << ap.channel << "," << ap.signal_dbm << "," << fixed(fix.lat, 6)
            << "," << fixed(fix.lon, 6) << "," << fixed(fix.alt, 1) << ",0.0,WIFI\n";
    }
    return out.str();
}

std::string format_gpx(const std::vector<ApInfo>& aps, const GpsFix& fix, const std::string& timestamp) {
    if (!fix.valid) {
        return {};
    }
    std::ostringstream out;
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
           "<gpx version=\"1.1\" creator=\"Threat Matrix\" xmlns=\"http://www.topografix.com/GPX/1/1\">\n";
    for (const auto& ap : aps) {
        out << "  <wpt lat=\"" << fixed(fix.lat, 6) << "\" lon=\"" << fixed(fix.lon, 6) << "\">\n"
            << "    <ele>" << fixed(fix.alt, 1) << "</ele>\n"
            << "    <time>" << xml_escape(timestamp) << "</time>\n"
            << "    <name>" << xml_escape(ap.ssid.empty() ? ap.bssid : ap.ssid) << "</name>\n"
            << "    <desc>"
            << xml_escape(ap.bssid + " ch" + std::to_string(ap.channel) + " " +
                          std::to_string(ap.signal_dbm) + "dBm " + ap.security)
            << "</desc>\n"
            << "  </wpt>\n";
    }
    out << "</gpx>\n";
    return out.str();
}

} // namespace model
