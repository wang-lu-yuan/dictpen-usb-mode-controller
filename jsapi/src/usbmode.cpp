#include "usbmode.hpp"

#include <fstream>
#include <cstdlib>
#include <stdexcept>

/* ──────────────────────────────────────────────
 * 构造
 * ────────────────────────────────────────────── */
UsbMode::UsbMode(const std::string& scriptPath, const std::string& configPath)
    : scriptPath_(scriptPath), configPath_(configPath), functions_(0)
{}

/* ──────────────────────────────────────────────
 * 功能开关
 * ────────────────────────────────────────────── */
UsbMode& UsbMode::enable(unsigned int funcs)
{
    functions_ |= funcs;
    return *this;
}

UsbMode& UsbMode::disable(unsigned int funcs)
{
    functions_ &= ~funcs;
    return *this;
}

unsigned int UsbMode::getFunctions() const
{
    return functions_;
}

UsbMode& UsbMode::setUmsConfig(const UmsConfig& cfg)
{
    umsConfig_ = cfg;
    return *this;
}

UsbMode::UmsConfig UsbMode::getUmsConfig() const
{
    return umsConfig_;
}

/* ──────────────────────────────────────────────
 * 控制接口（公开）
 * ────────────────────────────────────────────── */
void UsbMode::start()
{
    writeConfig();
    runScript("start");
}

void UsbMode::stop()
{
    runScript("stop");
}

void UsbMode::restart()
{
    writeConfig();
    runScript("restart");
}

/* ──────────────────────────────────────────────
 * 私有辅助
 * ────────────────────────────────────────────── */

/**
 * 按脚本期望的格式将功能位图写入 configPath_。
 * 脚本的 parameter_init() 逐行读取该文件：
 *   - 形如 "usb_mtp_en" 的行  → 开启对应功能
 *   - 形如 "key=value" 的行   → 设置对应参数
 */
void UsbMode::writeConfig() const
{
    std::ofstream f(configPath_, std::ios::trunc);
    if (!f.is_open())
        throw std::runtime_error("UsbMode: cannot open config file: " + configPath_);

    auto has = [this](Function fn) -> bool {
        return (functions_ & static_cast<unsigned int>(fn)) != 0;
    };

    // 顺序与脚本 bind_functions() 的优先级保持一致
    if (has(Function::MTP))        f << "usb_mtp_en\n";
    if (has(Function::MTP_RDONLY)) f << "usb_mtp_readonly_en\n";
    if (has(Function::ADB))        f << "usb_adb_en\n";
    if (has(Function::UMS)) {
        f << "usb_ums_en\n";
        f << "ums_block="            << umsConfig_.block                          << "\n";
        f << "ums_block_size="       << umsConfig_.blockSizeMB                   << "\n";
        f << "ums_block_type="       << umsConfig_.blockType                      << "\n";
        f << "ums_block_auto_mount=" << (umsConfig_.autoMount ? "on" : "off")    << "\n";
        if (umsConfig_.readOnly)     f << "ums_ro=on\n";
    }
    if (has(Function::NTB))   f << "usb_ntb_en\n";
    if (has(Function::ACM))   f << "usb_acm_en\n";
    if (has(Function::UAC1))  f << "usb_uac1_en\n";
    if (has(Function::UAC2))  f << "usb_uac2_en\n";
    if (has(Function::UVC))   f << "usb_uvc_en\n";
    if (has(Function::RNDIS)) f << "usb_rndis_en\n";
    if (has(Function::HID))   f << "usb_hid_en\n";
}

/**
 * 以 root 权限执行脚本。
 * 脚本本身需要有执行权限（chmod +x /etc/init.d/S98usbdevice）。
 * @throws std::runtime_error 若 system() 返回非零退出码
 */
void UsbMode::runScript(const std::string& action) const
{
    std::string cmd = scriptPath_ + " " + action;
    int ret = std::system(cmd.c_str());
    if (ret != 0)
        throw std::runtime_error(
            "UsbMode: script returned " + std::to_string(ret) +
            " for action '" + action + "'");
}
