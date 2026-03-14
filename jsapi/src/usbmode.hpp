#pragma once

#include <string>

/**
 * UsbMode - 封装对 /etc/init.d/S98usbdevice 脚本的调用
 *
 * 配置文件位于 /tmp/.usb_config（运行时），
 * 脚本首次 start 时会从 /etc/init.d/.usb_config 复制过来。
 */
class UsbMode {
public:
    /* ── 可开启的 USB 功能 ── */
    enum class Function : unsigned int {
        MTP        = 1u << 0,   // usb_mtp_en
        ADB        = 1u << 1,   // usb_adb_en
        UMS        = 1u << 2,   // usb_ums_en
        NTB        = 1u << 3,   // usb_ntb_en
        ACM        = 1u << 4,   // usb_acm_en
        UAC1       = 1u << 5,   // usb_uac1_en
        UAC2       = 1u << 6,   // usb_uac2_en
        UVC        = 1u << 7,   // usb_uvc_en
        RNDIS      = 1u << 8,   // usb_rndis_en
        HID        = 1u << 9,   // usb_hid_en
        MTP_RDONLY = 1u << 10,  // usb_mtp_readonly_en（附加选项，与 MTP 配合）
    };

    /* ── UMS 专属参数 ── */
    struct UmsConfig {
        std::string block       = "/userdata/ums_shared.img"; // ums_block
        int         blockSizeMB = 0;                           // ums_block_size（0=不新建）
        std::string blockType   = "fat";                       // ums_block_type
        bool        autoMount   = false;                       // ums_block_auto_mount
        bool        readOnly    = false;                       // ums_ro
    };

    /**
     * @param scriptPath  S98usbdevice 的绝对路径，默认 /etc/init.d/S98usbdevice
     * @param configPath  运行时配置文件路径，默认 /tmp/.usb_config
     */
    explicit UsbMode(
        const std::string& scriptPath = "/etc/init.d/S98usbdevice",
        const std::string& configPath = "/tmp/.usb_config");

    ~UsbMode() = default;

    /** 启用一个或多个 USB 功能（可用位或组合） */
    UsbMode& enable(unsigned int funcs);

    /** 禁用一个或多个 USB 功能 */
    UsbMode& disable(unsigned int funcs);

    /** 获取当前已启用的功能位图 */
    unsigned int getFunctions() const;

    /** 设置 UMS 专属参数 */
    UsbMode& setUmsConfig(const UmsConfig& cfg);

    /** 获取当前 UMS 参数副本 */
    UmsConfig getUmsConfig() const;

    /** 写入配置并执行 start */
    void start();

    /** 执行 stop：断开 UDC，终止 adbd / mtp-server */
    void stop();

    /** 写入配置并执行 restart */
    void restart();

private:
    std::string  scriptPath_;
    std::string  configPath_;
    unsigned int functions_;
    UmsConfig    umsConfig_;

    void writeConfig() const;
    void runScript(const std::string& action) const;
};

/* ── 位运算辅助重载 ── */
inline unsigned int operator|(UsbMode::Function a, UsbMode::Function b) {
    return static_cast<unsigned int>(a) | static_cast<unsigned int>(b);
}
inline unsigned int operator|(unsigned int a, UsbMode::Function b) {
    return a | static_cast<unsigned int>(b);
}
