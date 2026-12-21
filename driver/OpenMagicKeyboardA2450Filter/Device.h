#pragma once
#include <ntddk.h>
#include <wdf.h>
#include <vhf.h>
#include "ReportTransform.h"
typedef struct _A2450_DEVICE_CONTEXT {
    VHFHANDLE Media;
    BOOLEAN Ready;
    UCHAR LastMedia;
    A2450_TRANSFORM_STATE TransformState;
} A2450_DEVICE_CONTEXT, *PA2450_DEVICE_CONTEXT;
WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(A2450_DEVICE_CONTEXT, A2450GetDeviceContext);
