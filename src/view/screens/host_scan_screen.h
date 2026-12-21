/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_screen.h"
#include "nmap_hosts.h"
#include "process_runner.h"

#include <memory>
#include <string>
#include <vector>

namespace view::widgets {
class FocusList;
}

namespace screen {

// Guided network discovery: runs `nmap -sn -n <subnet>` as root on the active
// subnet, parses IP/MAC/vendor hosts into a list, and on Enter runs a fast
// TCP port scan (`nmap -Pn -F -T4`) streaming into a log view. ESC returns from
// the port scan to the host list. Scan output is saved to loot.
class HostScanScreen : public ModuleScreen {
  public:
    explicit HostScanScreen(ModuleContext& context);
    ~HostScanScreen() override;

  protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;
    bool handle_back() override;

  private:
    enum class Phase { Discovering, HostList, PortScan };
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    void populate_hosts();
    void start_port_scan(int32_t index);
    void append_log(const std::string& text);

    platform::ProcessRunner runner_;
    Phase phase_{Phase::Discovering};
    std::string subnet_;
    std::string output_;
    std::string scan_target_;
    std::vector<model::NmapHost> hosts_;
    std::unique_ptr<view::widgets::FocusList> list_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* log_label_{nullptr};
    lv_obj_t* log_box_{nullptr};
};

std::unique_ptr<ModuleScreen> create_host_scan_screen(ModuleContext& context);

} // namespace screen
