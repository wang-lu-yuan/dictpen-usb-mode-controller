#include "JSUsbMode.hpp"

/* ──────────────────────────────────────────────
 * 构造 / 析构
 * ────────────────────────────────────────────── */
JSUsbMode::JSUsbMode()
    : usbModeObj_(std::make_unique<UsbMode>())
{}

JSUsbMode::~JSUsbMode() {}

/* ──────────────────────────────────────────────
 * 同步方法实现
 * ────────────────────────────────────────────── */

/**
 * JS: usb.enable(UsbMode.MTP | UsbMode.ADB)
 * 参数：flags: number（USB 功能位或值）
 * 返回：undefined
 */
void JSUsbMode::enable(JQFunctionInfo &info)
{
    try
    {
        ASSERT(info.Length() == 1);
        JSContext *ctx = info.GetContext();
        unsigned int flags = static_cast<unsigned int>(
            JQNumber(ctx, info[0]).getInt32());
        get()->enable(flags);
        info.GetReturnValue().Set(JS_UNDEFINED);
    }
    catch (const std::exception &e)
    {
        info.GetReturnValue().ThrowInternalError(e.what());
    }
}

/**
 * JS: usb.disable(UsbMode.UMS)
 * 参数：flags: number（USB 功能位或值）
 * 返回：undefined
 */
void JSUsbMode::disable(JQFunctionInfo &info)
{
    try
    {
        ASSERT(info.Length() == 1);
        JSContext *ctx = info.GetContext();
        unsigned int flags = static_cast<unsigned int>(
            JQNumber(ctx, info[0]).getInt32());
        get()->disable(flags);
        info.GetReturnValue().Set(JS_UNDEFINED);
    }
    catch (const std::exception &e)
    {
        info.GetReturnValue().ThrowInternalError(e.what());
    }
}

/**
 * JS: usb.getFunctions()  →  number
 * 返回当前功能位图（整数）
 */
void JSUsbMode::getFunctions(JQFunctionInfo &info)
{
    try
    {
        ASSERT(info.Length() == 0);
        info.GetReturnValue().Set(
            static_cast<int>(get()->getFunctions()));
    }
    catch (const std::exception &e)
    {
        info.GetReturnValue().ThrowInternalError(e.what());
    }
}

/**
 * JS: usb.setUmsConfig({
 *   block?: string,
 *   blockSizeMB?: number,
 *   blockType?: string,
 *   autoMount?: boolean,
 *   readOnly?: boolean
 * })
 * 只更新传入的字段，未传字段保持原值。
 */
void JSUsbMode::setUmsConfig(JQFunctionInfo &info)
{
    try
    {
        ASSERT(info.Length() == 1);
        JSContext *ctx = info.GetContext();

        // 先取当前值，再按传入字段覆盖
        UsbMode::UmsConfig cfg = get()->getUmsConfig();

        JQObject obj(ctx, info[0]);

        JSValue vBlock = obj.getProperty("block");
        if (!JS_IsUndefined(vBlock))
            cfg.block = JQString(ctx, vBlock).getString();
        JS_FreeValue(ctx, vBlock);

        JSValue vSize = obj.getProperty("blockSizeMB");
        if (!JS_IsUndefined(vSize))
            cfg.blockSizeMB = JQNumber(ctx, vSize).getInt32();
        JS_FreeValue(ctx, vSize);

        JSValue vType = obj.getProperty("blockType");
        if (!JS_IsUndefined(vType))
            cfg.blockType = JQString(ctx, vType).getString();
        JS_FreeValue(ctx, vType);

        JSValue vAutoMount = obj.getProperty("autoMount");
        if (!JS_IsUndefined(vAutoMount))
            cfg.autoMount = JS_ToBool(ctx, vAutoMount) != 0;
        JS_FreeValue(ctx, vAutoMount);

        JSValue vRo = obj.getProperty("readOnly");
        if (!JS_IsUndefined(vRo))
            cfg.readOnly = JS_ToBool(ctx, vRo) != 0;
        JS_FreeValue(ctx, vRo);

        get()->setUmsConfig(cfg);
        info.GetReturnValue().Set(JS_UNDEFINED);
    }
    catch (const std::exception &e)
    {
        info.GetReturnValue().ThrowInternalError(e.what());
    }
}

/**
 * JS: usb.getUmsConfig()  →  object
 */
void JSUsbMode::getUmsConfig(JQFunctionInfo &info)
{
    try
    {
        ASSERT(info.Length() == 0);
        UsbMode::UmsConfig cfg = get()->getUmsConfig();
        info.GetReturnValue().Set(Bson::object{
            {"block",       cfg.block},
            {"blockSizeMB", cfg.blockSizeMB},
            {"blockType",   cfg.blockType},
            {"autoMount",   cfg.autoMount},
            {"readOnly",    cfg.readOnly}});
    }
    catch (const std::exception &e)
    {
        info.GetReturnValue().ThrowInternalError(e.what());
    }
}

/* ──────────────────────────────────────────────
 * 异步方法实现
 * ────────────────────────────────────────────── */

/**
 * JS: await usb.start()
 * 写入功能配置后调用 S98usbdevice start。
 * 该调用可能耗时（脚本内有 sleep），故在工作线程执行。
 */
void JSUsbMode::start(JQAsyncInfo &info)
{
    UsbMode *usb = get();
    info.doInBackground([usb]() {
        usb->start();
        return std::string{};          // 无返回值，仅用于触发 onPostExecute
    },
    [](JQFunctionInfo &cbInfo, std::string /*unused*/) {
        cbInfo.GetReturnValue().Set(JS_UNDEFINED);
    });
}

/**
 * JS: await usb.stop()
 * 断开 UDC，终止 adbd / mtp-server。
 */
void JSUsbMode::stop(JQAsyncInfo &info)
{
    UsbMode *usb = get();
    info.doInBackground([usb]() {
        usb->stop();
        return std::string{};
    },
    [](JQFunctionInfo &cbInfo, std::string /*unused*/) {
        cbInfo.GetReturnValue().Set(JS_UNDEFINED);
    });
}

/**
 * JS: await usb.restart()
 * 写入功能配置后调用 S98usbdevice restart。
 */
void JSUsbMode::restart(JQAsyncInfo &info)
{
    UsbMode *usb = get();
    info.doInBackground([usb]() {
        usb->restart();
        return std::string{};
    },
    [](JQFunctionInfo &cbInfo, std::string /*unused*/) {
        cbInfo.GetReturnValue().Set(JS_UNDEFINED);
    });
}

/* ──────────────────────────────────────────────
 * 模块工厂 + 功能常量
 * ────────────────────────────────────────────── */

/**
 * 向 JS 侧暴露 UsbMode 类及其静态常量，例如：
 *   UsbMode.MTP   → 0x001
 *   UsbMode.ADB   → 0x002
 *   ...
 */
extern JSValue createUsbMode(JQModuleEnv *env)
{
    JQFunctionTemplateRef tpl = JQFunctionTemplate::New(env, "UsbMode");
    tpl->InstanceTemplate()->setObjectCreator([]() {
        return new JSUsbMode();
    });

    /* 同步方法 */
    tpl->SetProtoMethod("enable",       &JSUsbMode::enable);
    tpl->SetProtoMethod("disable",      &JSUsbMode::disable);
    tpl->SetProtoMethod("getFunctions", &JSUsbMode::getFunctions);
    tpl->SetProtoMethod("setUmsConfig", &JSUsbMode::setUmsConfig);
    tpl->SetProtoMethod("getUmsConfig", &JSUsbMode::getUmsConfig);

    /* 异步方法 */
    tpl->SetProtoMethodPromise("start",   &JSUsbMode::start);
    tpl->SetProtoMethodPromise("stop",    &JSUsbMode::stop);
    tpl->SetProtoMethodPromise("restart", &JSUsbMode::restart);

    /* 静态常量：USB 功能标志位 */
    auto setConst = [&](const char *name, unsigned int val) {
        tpl->Set(name, static_cast<int>(val));
    };
    setConst("MTP",        static_cast<unsigned int>(UsbMode::Function::MTP));
    setConst("ADB",        static_cast<unsigned int>(UsbMode::Function::ADB));
    setConst("UMS",        static_cast<unsigned int>(UsbMode::Function::UMS));
    setConst("NTB",        static_cast<unsigned int>(UsbMode::Function::NTB));
    setConst("ACM",        static_cast<unsigned int>(UsbMode::Function::ACM));
    setConst("UAC1",       static_cast<unsigned int>(UsbMode::Function::UAC1));
    setConst("UAC2",       static_cast<unsigned int>(UsbMode::Function::UAC2));
    setConst("UVC",        static_cast<unsigned int>(UsbMode::Function::UVC));
    setConst("RNDIS",      static_cast<unsigned int>(UsbMode::Function::RNDIS));
    setConst("HID",        static_cast<unsigned int>(UsbMode::Function::HID));
    setConst("MTP_RDONLY", static_cast<unsigned int>(UsbMode::Function::MTP_RDONLY));

    JSUsbMode::InitTpl(tpl);
    return tpl->CallConstructor();
}
