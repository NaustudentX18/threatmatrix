/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Feeds for the M2 visualisation engine. A feed is a source of raw
// observations: time-domain samples for the spectrum pipeline and a Wi-Fi link
// RSSI reading for the chart. The interface keeps real hardware telemetry and
// synthetic bench data behind the same contract; every implementation says
// which one it is so the UI can label synthetic data honestly.
namespace model {

struct RssiReading {
    bool connected{false};
    std::string interface_name;
    std::string ssid;
    int32_t signal_dbm{0};
};

// Pure parser for `iw dev <interface> link` output. A connected link yields a
// reading with connected=true, SSID and the signal in dBm. "Not connected." or
// any other non-empty output without a link yields connected=false. Empty
// output yields nullopt (nothing was observed).
std::optional<RssiReading> parse_iw_link(const std::string& output,
                                         const std::string& interface_name = {});

class FeedSource {
  public:
    virtual ~FeedSource() = default;

    // Short stable name for diagnostics ("synthetic", "iw-link").
    virtual const char* name() const = 0;
    // True when the data is generated rather than measured.
    virtual bool synthetic() const = 0;

    // Fills `samples` with one time-domain frame. Returns false when this
    // source has no sample stream.
    virtual bool read_samples(std::vector<float>& samples) = 0;

    // Fills `out` with the current RSSI reading. Returns false when there is
    // no live link or this source has no RSSI.
    virtual bool read_rssi(RssiReading& out) = 0;
};

// Deterministic synthetic feed for the bench and the demo view when no RF
// front-end is attached. It is always labelled synthetic by the UI. A small
// LCG provides a reproducible noise floor plus three drifting tones so the
// spectrum and waterfall have real structure to render.
class SyntheticFeed : public FeedSource {
  public:
    explicit SyntheticFeed(std::size_t frame_size = 128, uint32_t seed = 0x12345678u);

    const char* name() const override { return "synthetic"; }
    bool synthetic() const override { return true; }

    bool read_samples(std::vector<float>& samples) override;
    bool read_rssi(RssiReading& out) override;

    std::size_t frame_size() const { return frame_size_; }

  private:
    std::size_t frame_size_;
    uint32_t state_;
    uint32_t frame_{0};
};

// Real RSSI from `iw dev <interface> link`. The screen runs the command
// asynchronously and hands each completed output to ingest(); parsing and
// state stay here so they are host-testable.
class IwLinkFeed : public FeedSource {
  public:
    explicit IwLinkFeed(std::string interface_name = {});

    const char* name() const override { return "iw-link"; }
    bool synthetic() const override { return false; }

    bool read_samples(std::vector<float>& samples) override;
    bool read_rssi(RssiReading& out) override;

    // Feed one complete command output. Clears the previous reading when the
    // output says the link is down.
    void ingest(const std::string& iw_link_output);

    bool has_reading() const { return reading_.has_value(); }
    const std::string& interface_name() const { return interface_name_; }

  private:
    std::string interface_name_;
    std::optional<RssiReading> reading_;
};

} // namespace model
