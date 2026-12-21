// Experimental device-specific lower filter for the two A2450 keyboard collections.
#include "Device.h"
DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD AddKeyboard;
EVT_WDF_IO_QUEUE_IO_READ OnRead;
EVT_WDF_OBJECT_CONTEXT_CLEANUP CleanupKeyboard;

// Consumer Control, report ID 1, eight variable bits in top-row order.
static UCHAR ConsumerDescriptor[] = {
    0x05,0x0c,0x09,0x01,0xa1,0x01,0x85,1,0x15,0,0x25,1,
    0x75,1,0x95,8,0x09,0x70,0x09,0x6f,0x09,0xb6,0x09,0xcd,
    0x09,0xb5,0x09,0xe2,0x09,0xea,0x09,0xe9,0x81,2,0xc0
};

NTSTATUS DriverEntry(PDRIVER_OBJECT driver, PUNICODE_STRING path)
{
    WDF_DRIVER_CONFIG config;
    WDF_DRIVER_CONFIG_INIT(&config, AddKeyboard);
    return WdfDriverCreate(driver, path, WDF_NO_OBJECT_ATTRIBUTES, &config, WDF_NO_HANDLE);
}

VOID CleanupKeyboard(WDFOBJECT device)
{
    PA2450_DEVICE_CONTEXT ctx = A2450GetDeviceContext(device);
    if (ctx->Media) VhfDelete(ctx->Media, TRUE);
}

static BOOLEAN SupportedCollection(PWDFDEVICE_INIT init)
{
    static const UNICODE_STRING usb = RTL_CONSTANT_STRING(
        L"HID\\VID_05AC&PID_029C&MI_01&Col01");
    static const UNICODE_STRING bt = RTL_CONSTANT_STRING(
        L"HID\\{00001124-0000-1000-8000-00805f9b34fb}_VID&0001004c_PID&029c&Col01");
    WCHAR ids[512];
    ULONG size = 0, start = 0;
    if (!NT_SUCCESS(WdfFdoInitQueryProperty(init, DevicePropertyHardwareID,
                    sizeof(ids), ids, &size)) || size > sizeof(ids)) return FALSE;
    for (ULONG i=0; i<size/sizeof(WCHAR); ++i) {
        UNICODE_STRING id;
        if (ids[i]) continue;
        if (i == start) break;
        RtlInitUnicodeString(&id, ids + start);
        if (RtlEqualUnicodeString(&id, &usb, TRUE) ||
            RtlEqualUnicodeString(&id, &bt, TRUE)) return TRUE;
        start = i + 1;
    }
    return FALSE;
}

NTSTATUS AddKeyboard(WDFDRIVER driver, PWDFDEVICE_INIT init)
{
    WDFDEVICE device;
    WDF_OBJECT_ATTRIBUTES attr;
    WDF_IO_QUEUE_CONFIG queue;
    VHF_CONFIG config;
    PA2450_DEVICE_CONTEXT ctx;
    NTSTATUS status;
    BOOLEAN supported = SupportedCollection(init);
    UNREFERENCED_PARAMETER(driver);
    WdfFdoInitSetFilter(init);
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attr, A2450_DEVICE_CONTEXT);
    attr.EvtCleanupCallback = CleanupKeyboard;
    status = WdfDeviceCreate(&init, &attr, &device);
    if (!NT_SUCCESS(status)) return status;
    if (!supported) return STATUS_SUCCESS;
    ctx = A2450GetDeviceContext(device);
    A2450TransformStateInit(&ctx->TransformState);

    VHF_CONFIG_INIT(&config, WdfDeviceWdmGetDeviceObject(device),
                    sizeof(ConsumerDescriptor), ConsumerDescriptor);
    status = VhfCreate(&config, &ctx->Media);
    if (NT_SUCCESS(status)) {
        ctx->Ready = NT_SUCCESS(VhfStart(ctx->Media));
    } else {
        ctx->Media = NULL;
    }
    // Only serialize keyboard reads. Let KMDF forward all other requests.
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&queue, WdfIoQueueDispatchSequential);
    queue.PowerManaged = WdfFalse;
    queue.EvtIoRead = OnRead;
    return WdfIoQueueCreate(device, &queue, WDF_NO_OBJECT_ATTRIBUTES, WDF_NO_HANDLE);
}
