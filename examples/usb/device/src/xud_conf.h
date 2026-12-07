// Copyright 2016-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

#ifndef XUD_CONF_H
#define XUD_CONF_H

#include "app_usb_indices.h"

/* MS OS 2.0 descriptors: bind WinUSB to both interfaces of the composite device.
 * The function subset interface numbers must match the configuration descriptor
 * (INTERFACE_NUMBER_CONTROL / INTERFACE_NUMBER_DFU in app_usb_indices.h).
 * Plain literals because this header is also included from assembly. */
#define XUD_ENABLE_MSOS_CONTROL_DESCS       1
#define XUD_ENABLE_MSOS_DFU_DESCS           1
#define XUD_INTERFACE_NUMBER_MISC_CONTROL   INTERFACE_NUMBER_CONTROL
#define XUD_INTERFACE_NUMBER_DFU            INTERFACE_NUMBER_DFU

#define XUD_POWERMODE XUD_PWR_BUS

#endif // XUD_CONF_H
