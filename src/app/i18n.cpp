/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "i18n.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <unordered_map>

namespace app {
namespace i18n {
namespace {

struct Entry {
    const char* en;
    const char* ja;
    const char* zh;
};

// UI strings translated for English, Japanese and Simplified Chinese. Technical
// module names may stay English in the table when that is the normal term.
const Entry kEntries[] = {
    {"Wi-Fi", "Wi-Fi", "Wi-Fi"},
    {"Bluetooth", "Bluetooth", "蓝牙"},
    {"Network", "ネットワーク", "网络"},
    {"Signal", "シグナル", "信号"},
    {"Hardware I/O", "ハードウェア I/O", "硬件 I/O"},
    {"System", "システム", "系统"},
    {"Controls", "コントロール", "控制"},
    {"Workflow", "ワークフロー", "工作流"},
    {"User scripts", "ユーザースクリプト", "用户脚本"},
    {"RADIOS & RECON", "無線と偵察", "无线与侦察"},
    {"TOOLS & HARDWARE", "ツールとハードウェア", "工具与硬件"},
    {"SYSTEM", "システム", "系统"},
    {"tool", "ツール", "工具"},
    {"tools", "ツール", "工具"},
    {"Loot", "戦利品", "战利品"},
    {"Settings", "設定", "设置"},
    {"About", "情報", "关于"},
    {"Terminal", "ターミナル", "终端"},
    {"Engagement", "エンゲージメント", "项目记录"},
    {"Loot manager", "ルート管理", "战利品管理"},
    {"Payloads", "ペイロード", "载荷"},
    {"Automation", "自動化", "自动化"},
    {"WebUI remote", "WebUI リモート", "WebUI 远程"},
    {"Scan networks", "ネットワークをスキャン", "扫描网络"},
    {"Wi-Fi Monitor", "Wi-Fi モニター", "Wi-Fi 监控"},
    {"Injection test", "インジェクションテスト", "注入测试"},
    {"Wi-Fi attack", "Wi-Fi 攻撃", "Wi-Fi 攻击"},
    {"Probe sniffer", "プローブスニファー", "探针嗅探"},
    {"Packet monitor", "パケットモニター", "数据包监控"},
    {"WiFi Guardian", "WiFi ガーディアン", "WiFi 守护者"},
    {"Wardrive scan", "ワードライブスキャン", "步行扫描"},
    {"BLE Scanner", "BLE スキャナー", "BLE 扫描器"},
    {"Host scan", "ホストスキャン", "主机扫描"},
    {"Signal Matrix", "シグナルマトリクス", "信号矩阵"},
    {"Radio test", "ラジオテスト", "射频测试"},
    {"Radio Test", "ラジオテスト", "射频测试"},
    {"Interface info", "インターフェース情報", "接口信息"},
    {"AP list", "AP リスト", "AP 列表"},
    // Settings
    {"Colour mode", "カラーモード", "颜色模式"},
    {"Accent theme", "アクセントテーマ", "强调色主题"},
    {"Brightness", "明るさ", "亮度"},
    {"Screen timeout", "画面タイムアウト", "屏幕超时"},
    {"Rotation", "回転", "旋转"},
    {"PIN lock", "PIN ロック", "PIN 锁"},
    {"Loot export", "戦利品のエクスポート", "战利品导出"},
    {"Ethernet", "イーサネット", "以太网"},
    {"Battery", "バッテリー", "电池"},
    {"Language", "言語", "语言"},
    {"APPEARANCE", "外観", "外观"},
    {"SECURITY", "セキュリティ", "安全"},
    {"DATA", "データ", "数据"},
    {"DEVICE", "デバイス", "设备"},
    {"Dark", "ダーク", "深色"},
    {"Light", "ライト", "浅色"},
    {"Never", "なし", "从不"},
    {"Not set", "未設定", "未设置"},
    {"On", "オン", "开"},
    {"Off", "オフ", "关"},
    {"Connected", "接続済み", "已连接"},
    {"Not connected", "未接続", "未连接"},
    {"Not present", "なし", "不存在"},
    {"Charging", "充電中", "充电中"},
    {"Unknown", "不明", "未知"},
    {"English", "英語", "英语"},
    {"Japanese", "日本語", "日语"},
    {"Simplified Chinese", "簡体字中国語", "简体中文"},
    {"System language", "システム言語", "跟随系统"},
    // Navigation / states
    {"Move", "移動", "移动"},
    {"Open", "開く", "打开"},
    {"Back", "戻る", "返回"},
    {"Select", "選択", "选择"},
    {"Adjust", "調整", "调整"},
    {"Next", "次へ", "下一个"},
    {"Run", "実行", "运行"},
    {"Stop", "停止", "停止"},
    {"Exit", "終了", "退出"},
    {"Accept", "同意", "接受"},
    {"Clear", "クリア", "清除"},
    {"Preview", "プレビュー", "预览"},
    {"Export", "エクスポート", "导出"},
    {"Scroll", "スクロール", "滚动"},
    {"Back one level", "1つ戻る", "返回上一级"},
    {"Exit app", "アプリ終了", "退出应用"},
    {"Keyboard", "キーボード", "键盘"},
    {"NOT AVAILABLE", "利用不可", "不可用"},
    {"AUTHORIZED USE ONLY", "許可された使用のみ", "仅限授权使用"},
    {"STARTING", "開始中", "启动中"},
    {"RUNNING", "実行中", "运行中"},
    {"FAILED", "失敗", "失败"},
    {"ready", "準備完了", "就绪"},
    {"active", "アクティブ", "活动"},
    {"unavailable", "利用不可", "不可用"},
    {"filter", "絞り込み", "筛选"},
    // First run
    {"Authorized use", "許可された使用", "授权使用"},
    {"I am authorized to test", "テストを許可されています", "我已获得测试授权"},
    // About
    {"Armed modules: none in this build.",
     "有効なモジュール: このビルドにはありません。",
     "已启用模块：此构建中无。"},
};

const std::unordered_map<std::string, const Entry*>& dictionary() {
    static const std::unordered_map<std::string, const Entry*> map = [] {
        std::unordered_map<std::string, const Entry*> result;
        for (const auto& entry : kEntries) {
            result.emplace(entry.en, &entry);
        }
        return result;
    }();
    return map;
}

model::Language g_language = model::Language::English;

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

} // namespace

model::Language resolve_language(model::Language language) {
    if (language != model::Language::System) {
        return language;
    }
    const char* env = std::getenv("LC_ALL");
    if (env == nullptr || env[0] == '\0') {
        env = std::getenv("LC_MESSAGES");
    }
    if (env == nullptr || env[0] == '\0') {
        env = std::getenv("LANG");
    }
    if (env == nullptr) {
        return model::Language::English;
    }
    const std::string value = lower(env);
    if (value.rfind("ja", 0) == 0) {
        return model::Language::Japanese;
    }
    if (value.rfind("zh", 0) == 0) {
        return model::Language::SimplifiedChinese;
    }
    return model::Language::English;
}

void set_language(model::Language language) {
    g_language = resolve_language(language);
}

model::Language active_language() {
    return g_language;
}

void reset_for_tests() {
    g_language = model::Language::English;
}

std::string tr(const std::string& english) {
    if (g_language == model::Language::English) {
        return english;
    }
    const auto it = dictionary().find(english);
    if (it == dictionary().end()) {
        return english;
    }
    return g_language == model::Language::Japanese ? it->second->ja : it->second->zh;
}

std::string tr(const char* english) {
    return english ? tr(std::string(english)) : std::string();
}

std::string language_label(model::Language language) {
    switch (language) {
    case model::Language::System:
        return tr("System language");
    case model::Language::English:
        return "English";
    case model::Language::Japanese:
        return "日本語";
    case model::Language::SimplifiedChinese:
        return "简体中文";
    }
    return "English";
}

model::Language cycle_language(model::Language current, int direction) {
    const model::Language order[] = {model::Language::System,
                                     model::Language::English,
                                     model::Language::Japanese,
                                     model::Language::SimplifiedChinese};
    int index = 0;
    for (int i = 0; i < 4; ++i) {
        if (order[i] == current) {
            index = i;
            break;
        }
    }
    index = (index + (direction >= 0 ? 1 : 3)) % 4;
    return order[index];
}

} // namespace i18n
} // namespace app
