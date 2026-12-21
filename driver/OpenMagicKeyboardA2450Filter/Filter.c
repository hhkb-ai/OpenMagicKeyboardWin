// Lower filter between kbdhid and the keyboard collection PDO.
#include "Device.h"
EVT_WDF_REQUEST_COMPLETION_ROUTINE CompleteRead;
EVT_WDF_IO_QUEUE_IO_READ OnRead;

VOID OnRead(WDFQUEUE queue, WDFREQUEST request, size_t length)
{
    WDFDEVICE device = WdfIoQueueGetDevice(queue);
    UNREFERENCED_PARAMETER(length);
    WdfRequestFormatRequestUsingCurrentType(request);
    WdfRequestSetCompletionRoutine(request, CompleteRead, A2450GetDeviceContext(device));
    if (!WdfRequestSend(request, WdfDeviceGetIoTarget(device), WDF_NO_SEND_OPTIONS))
        WdfRequestComplete(request, WdfRequestGetStatus(request));
}

static BOOLEAN SendMedia(PA2450_DEVICE_CONTEXT ctx, UCHAR bits)
{
    UCHAR data[2] = {1, bits};
    HID_XFER_PACKET packet = {data, sizeof(data), 1};
    if (ctx->LastMedia == bits) return TRUE;
    if (!NT_SUCCESS(VhfReadReportSubmit(ctx->Media, &packet))) return FALSE;
    ctx->LastMedia = bits;
    return TRUE;
}

VOID CompleteRead(WDFREQUEST request, WDFIOTARGET target,
                  PWDF_REQUEST_COMPLETION_PARAMS params, WDFCONTEXT context)
{
    PA2450_DEVICE_CONTEXT ctx = context;
    NTSTATUS status = params->IoStatus.Status;
    ULONG_PTR n = params->IoStatus.Information;
    PVOID buffer = NULL;
    UNREFERENCED_PARAMETER(target);
    if (NT_SUCCESS(status) && n == A2450_REPORT_LENGTH &&
        NT_SUCCESS(WdfRequestRetrieveOutputBuffer(request, n, &buffer, NULL))) {
        UCHAR *report = buffer;
        if (report[0] == A2450_REPORT_ID) {
            UCHAR copy[A2450_REPORT_LENGTH];
            A2450TransformKeyboardReport(report, n, &ctx->TransformState);
            RtlCopyMemory(copy, report, sizeof(copy));
            if (ctx->Ready) {
                UCHAR bits = A2450TopRow(copy, &ctx->TransformState);
                if (SendMedia(ctx, bits)) RtlCopyMemory(report, copy, sizeof(copy));
            }
        }
    }
    WdfRequestCompleteWithInformation(request, status, n);
}
