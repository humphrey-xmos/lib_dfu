// Copyright 2016-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

#ifndef ENDPOINT0_H
#define ENDPOINT0_H

#include <xccompat.h>
#include "control.h"
#include "dfu_interface.h"
#include "xud_device.h"

void Endpoint0(chanend chan_ep0_out, chanend chan_ep0_in, CLIENT_INTERFACE_ARRAY(control, i_control, 1), CLIENT_INTERFACE(i_dfu, dfuInterface));

#endif // ENDPOINT0_H
