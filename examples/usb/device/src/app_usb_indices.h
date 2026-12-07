// Copyright 2015-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

#ifndef APP_USB_INDICES_H
#define APP_USB_INDICES_H

enum usb_interfaces {
    INTERFACE_NUMBER_CONTROL = 0,
    INTERFACE_NUMBER_DFU = 1,
    INTERFACE_NUMBER_NUM = 2,
};

enum usb_string_indices {
    USER_SERIAL_NUMBER_STR_INDEX = 0,
    USER_MANUFACTURER_STR_INDEX = 0x01,
    USER_PRODUCT_STR_INDEX = 0x02,
    USER_PRODUCT_INTERFACE_STR_INDEX = 0x03,
    USER_DFU_INTERFACE_STR_INDEX = 0x04
};

#endif /* APP_USB_INDICES_H */
