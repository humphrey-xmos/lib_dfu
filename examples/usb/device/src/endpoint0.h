// Copyright 2016-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

#ifndef ENDPOINT0_H
#define ENDPOINT0_H

#include <xccompat.h>
#include "control.h"
#include "dfu_interface.h"
#include "xud_device.h"

#define EP0_MAX_PACKET_SIZE     64

#define BCD_DEVICE              0x0100

/* Vendor specific class defines */
#define VENDOR_SPECIFIC_CLASS    0xff
#define VENDOR_SPECIFIC_SUBCLASS 0xff
#define VENDOR_SPECIFIC_PROTOCOL 0xff

void Endpoint0(chanend chan_ep0_out, chanend chan_ep0_in, CLIENT_INTERFACE_ARRAY(control, i_control, 1), CLIENT_INTERFACE(i_dfu, dfuInterface));

#endif // ENDPOINT0_H
