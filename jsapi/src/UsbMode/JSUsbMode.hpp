#pragma once

#include "../usbmode.hpp"
#include <jqutil_v2/jqutil.h>
#include <memory>
#include <mutex>

using namespace JQUTIL_NS;

/**
 * JSUsbMode - 将 UsbMode 暴露给 QuickJS 运行时。
 *
 * JS 侧用法示例：
 *   const usb = new UsbMode();
 *   usb.enable(UsbMode.MTP | UsbMode.ADB);
 *   await usb.start();
 *
 * 所有可能阻塞的操作（start / stop / restart）以 Promise 方式暴露；
 * 纯内存读写操作以同步方式暴露。
 */
class JSUsbMode : public JQPublishObject
{
public:
    JSUsbMode();
    ~JSUsbMode();

    /* ── 同步方法 ── */

    /** enable(flags: number): void  — 启用 USB 功能位 */
    void enable(JQFunctionInfo &info);

    /** disable(flags: number): void — 禁用 USB 功能位 */
    void disable(JQFunctionInfo &info);

    /** getFunctions(): number       — 返回当前功能位图 */
    void getFunctions(JQFunctionInfo &info);

    /**
     * setUmsConfig(cfg: {
     *   block?: string,
     *   blockSizeMB?: number,
     *   blockType?: string,
     *   autoMount?: boolean,
     *   readOnly?: boolean
     * }): void
     */
    void setUmsConfig(JQFunctionInfo &info);

    /** getUmsConfig(): object — 返回当前 UMS 配置 */
    void getUmsConfig(JQFunctionInfo &info);

    /* ── 异步方法（返回 Promise） ── */

    /** start(): Promise<void>   — 写入配置并调用 S98usbdevice start */
    void start(JQAsyncInfo &info);

    /** stop(): Promise<void>    — 调用 S98usbdevice stop */
    void stop(JQAsyncInfo &info);

    /** restart(): Promise<void> — 写入配置并调用 S98usbdevice restart */
    void restart(JQAsyncInfo &info);

private:
    std::unique_ptr<UsbMode> usbModeObj_;
    mutable std::mutex       mutex_;

    UsbMode* get() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return usbModeObj_.get();
    }
};

extern JSValue createUsbMode(JQModuleEnv *env);
