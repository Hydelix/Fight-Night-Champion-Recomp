#include "kernel/exports.h"
#include "xdk/hle.h"

// An Xbox Live Vision camera is optional. Report it unplugged without accessing a PC camera.
namespace {
constexpr uint32_t kDisconnected = 1167; // ERROR_DEVICE_NOT_CONNECTED
KERNEL_EXPORT(0x21D, XUsbcamGetState) { return 0; }
KERNEL_EXPORT(0x222, XUsbcamCreate) { return kDisconnected; }
KERNEL_EXPORT(0x223, XUsbcamDestroy) { return 0; }
KERNEL_EXPORT(0x21A, XUsbcamSetCaptureMode) { return kDisconnected; }
KERNEL_EXPORT(0x21C, XUsbcamSetConfig) { return kDisconnected; }
KERNEL_EXPORT(0x21E, XUsbcamReadFrame) { return kDisconnected; }
KERNEL_EXPORT(0x220, XUsbcamSetView) { return kDisconnected; }
}

// The startup worker can request an update before the object at +20 is
// attached. Defer as for a non-ready object, allowing the normal retry at
// 82E3E630. Preserve the original method whenever the object is present.
PPC_EXTERN_FUNC(__imp__sub_82E3E5A0);
PPC_FUNC(sub_82E3E5A0) {
    const uint32_t self = uint32_t(ctx.r[3]);
    if (self && !kernel::R32(self + 20)) {
        kernel::W8(self + 24, 1);
        return;
    }
    __imp__sub_82E3E5A0(ctx, base);
}
