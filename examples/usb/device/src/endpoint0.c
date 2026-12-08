// Copyright 2025-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include <platform.h>

#include "config.h"
// #include "control.h"
#include "dfu_interface.h"
#include "dfu_usb_descriptors.h"
#include "dfu_usb_requests.h"
#include "endpoint0.h"
#include "msos_helpers.h"
#include "xud_ep0_msos_descriptors.h"
#include "transport_usb.h"

#include "xccompat.h"
#include "xud_device.h"

#include "app_usb_indices.h"

_Static_assert(XUD_INTERFACE_NUMBER_MISC_CONTROL == INTERFACE_NUMBER_CONTROL, "MSOS control interface number mismatch");
_Static_assert(XUD_INTERFACE_NUMBER_DFU == INTERFACE_NUMBER_DFU, "MSOS DFU interface number mismatch");

#define MAX_BULK_PACKET_SIZE    512     /* bytes */

#ifndef USB_BMREQ_H2D_VENDOR_INT
#define USB_BMREQ_H2D_VENDOR_INT    ((USB_BM_REQTYPE_DIRECTION_H2D << 7) | \
                                    (USB_BM_REQTYPE_TYPE_VENDOR << 5) | \
                                    (USB_BM_REQTYPE_RECIP_INTER))
#endif

/* Device Descriptor */
static unsigned char devDesc[] =
{
    0x12,                           /* 0  bLength */
    USB_DESCTYPE_DEVICE,            /* 1  bdescriptorType */
    (XUD_BCD_USB & 0xFF),           /* 2  bcdUSB */
    (XUD_BCD_USB >> 8),             /* 3  bcdUSB */
    USB_CLASS_USE_CLASS,            /* 4  bDeviceClass (from xud_std_descriptors.h) */
    0,                              /* 5  bDeviceSubClass */
    0,                              /* 6  bDeviceProtocol */
    0x40,                           /* 7  bMaxPacketSize */
    (VENDOR_ID & 0xFF),             /* 8  idVendor */
    (VENDOR_ID >> 8),               /* 9  idVendor */
    (PRODUCT_ID & 0xFF),            /* 10 idProduct */
    (PRODUCT_ID >> 8),              /* 11 idProduct */
    (DFU_BCD_DEVICE & 0xFF),        /* 12 bcdDevice */
    (DFU_BCD_DEVICE >> 8),          /* 13 bcdDevice */
    USER_MANUFACTURER_STR_INDEX,    /* 14 iManufacturer */
    USER_PRODUCT_STR_INDEX,         /* 15 iProduct */
    USER_SERIAL_NUMBER_STR_INDEX,   /* 16 iSerialNumber */
    0x01                            /* 17 bNumConfigurations */
};

/* Configuration Descriptor */
/* Config header + control interface + DFU interface + DFU functional descriptor */
#define CFG_DESC_TOTAL_LEN      (9 + 9 + 9 + 9)

static unsigned char cfgDesc[] =
{
    0x09,                               /* 0  bLength */
    USB_DESCTYPE_CONFIGURATION,         /* 1  bDescriptortype */
    (CFG_DESC_TOTAL_LEN & 0xFF),        /* 2  wTotalLength */
    (CFG_DESC_TOTAL_LEN >> 8),          /* 3  wTotalLength */
    INTERFACE_NUMBER_NUM,               /* 4  bNumInterfaces */
    0x01,                               /* 5  bConfigurationValue */
    0x00,                               /* 6  iConfiguration */
    XUD_GET_BMATTR_POWERMODE(),         /* 7  bmAttributes */
    XUD_BMAX_POWER,                     /* 8  bMaxPower */

    /* Vendor specific control interface - interfaces must appear in ascending order */
    0x09,                               /* 0  bLength */
    USB_DESCTYPE_INTERFACE,             /* 1  bDescriptorType */
    INTERFACE_NUMBER_CONTROL,           /* 2  bInterfaceNumber */
    0x00,                               /* 3  bAlternateSetting */
    0x00,                               /* 4: bNumEndpoints */
    USB_CLASS_VENDOR_SPECIFIC,          /* 5: bInterfaceClass */
    USB_CLASS_VENDOR_SPECIFIC,          /* 6: bInterfaceSubClass */
    USB_CLASS_VENDOR_SPECIFIC,          /* 7: bInterfaceProtocol*/
    USER_PRODUCT_INTERFACE_STR_INDEX,   /* 8  iInterface */

    /* DFU */
    0x09,                               /* 0 bLength : Size of this descriptor, in bytes. (field size 1 bytes) */
    USB_DESCTYPE_INTERFACE,             /* 1 bDescriptorType : INTERFACE descriptor. (field size 1 bytes) */
    INTERFACE_NUMBER_DFU,               /* 2 bInterfaceNumber : Index of this interface. (field size 1 bytes) */
    0x00,                               /* 3 bAlternateSetting : Index of this setting. (field size 1 bytes) */
    0x00,                               /* 4 bNumEndpoints : 0 endpoints. (field size 1 bytes) */
    USB_CLASS_DFU,                      /* 5 bInterfaceClass : DFU. (Application Specific) (field size 1 bytes) */
    DFU_INTF_SUBCLASS_DFU,              /* 6 bInterfaceSubclass : (field size 1 bytes) */
    DFU_INTERFACE_PROTOCOL_RUNTIME,     /* 7 bInterfaceProtocol : Runtime. */
    DFU_INTERFACE_STR_INDEX,            /* 8 iInterface */
   
    /* DFU 1.1 Run-Time DFU Functional Descriptor */
    0x09,                               /* 0    Size */
    DFU_FUNC_DESC_TYPE,                 /* 1    bDescriptorType : DFU FUNCTIONAL */
    DFU_FUNC_ATTRS,                     /* 2    bmAttributes */
    DFU_DETACH_TIME_OUT & 0xFF,         /* 3    wDetachTimeOut */
    (DFU_DETACH_TIME_OUT >> 8) & 0xFF,  /* 4    wDetachTimeOut */
    DFU_TRANSFER_SIZE_BYTES & 0xFF,         /* 5    wTransferSize */
    (DFU_TRANSFER_SIZE_BYTES >> 8) & 0xFF,  /* 6    wTransferSize */
    DFU_FUNC_BCD_DFU_VERSION & 0xFF,        /* 7    bcdDFUVersion */
    (DFU_FUNC_BCD_DFU_VERSION >> 8) & 0xFF, /* 8    bcdDFUVersion */
};

_Static_assert(sizeof(cfgDesc) == CFG_DESC_TOTAL_LEN, "CFG_DESC_TOTAL_LEN does not match cfgDesc");

static char * stringDescriptors[] =
{
    "\x09\x04",                             // Language ID string (US English)
    "XMOS",                                 // iManufacturer
    "XMOS Custom DFU",                      // iProduct
    "Product Interface",                    // iInterface
    "DFU Interface",                        // iInterface
};

/* Endpoint 0 Task */
void Endpoint0(chanend chan_ep0_out, chanend chan_ep0_in, CLIENT_INTERFACE_ARRAY(control, i_control, 1), CLIENT_INTERFACE(i_dfu, dfuInterface))
{
    USB_SetupPacket_t sp;
    XUD_BusSpeed_t usbBusSpeed;
    XUD_ep ep0_out = XUD_InitEp(chan_ep0_out);
    XUD_ep ep0_in  = XUD_InitEp(chan_ep0_in);

    unsigned char g_currentConfig = 0;

    XUD_Init_Ep0_Msos_Descriptors();

    control_init();
    control_register_resources(i_control, 1);

    while(1)
    {
        /* Returns XUD_RES_OKAY on success */
        XUD_Result_t result = USB_GetSetupPacket(ep0_out, ep0_in, &sp);

        if(result == XUD_RES_OKAY)
        {
            result = XUD_RES_ERR; /* Start with error - will be set to OK if the next block is successful */
           
            unsigned bmRequestType = (unsigned)((sp.bmRequestType.Direction << 7) | (sp.bmRequestType.Type << 5) | (sp.bmRequestType.Recipient));
            switch(bmRequestType)
            {
                case USB_BMREQ_H2D_STANDARD_DEV:
                    /* Inspect for actual request */
                    if (sp.bRequest == USB_SET_CONFIGURATION)
                    {
                        /* Standard request: SetConfiguration */

                        /* Check if moving into a configured state */
                        if((g_currentConfig == 0) && (sp.wValue == 1))
                        {
                            dfu_usb_set_configured_state();
                            /* Consider host active with valid driver at this point */
                        }
                        g_currentConfig = (unsigned char)sp.wValue;

                        /* We want to run USB_StandardsRequests() implementation also.
                         * Don't modify result and don't call XUD_DoSetRequestStatus() */
                    }
                    break;

                case USB_BMREQ_D2H_STANDARD_DEV:
                    if ((sp.bRequest == USB_GET_DESCRIPTOR) &&
                        ((sp.wValue & 0xff00) == (USB_DESCTYPE_BOS << 8))) {
                        /* Must match the interface count used for the MSOS set, or the
                         * length advertised in the BOS won't match the set returned */
                        result = XUD_GetBosDescriptor(dfu_is_mode_active() ? 1 : INTERFACE_NUMBER_NUM,
                                                      ep0_out, ep0_in, &sp);
                    }
                    break;

                case USB_BMREQ_H2D_VENDOR_DEV:
                    result = USB_H2D_VendorRequest(ep0_out, ep0_in, &sp, i_control);
                    break;

                case USB_BMREQ_D2H_VENDOR_DEV:
                    if ((sp.bRequest == XUD_REQUEST_GET_MSOS_DESCRIPTOR) &&
                        (sp.wIndex == MS_OS_20_DESCRIPTOR_INDEX)) {
                        /* DFU mode descriptors (DFUcfgDesc) have a single interface */
                        result = XUD_GetMsosDescriptor(dfu_is_mode_active() ? 1 : INTERFACE_NUMBER_NUM,
                                                       ep0_out, ep0_in, &sp);

                    } else {
                        result = USB_D2H_VendorRequest(ep0_out, ep0_in, &sp, i_control);
                    }
                    break;

                case USB_BMREQ_H2D_VENDOR_INT:
                    // Handle XMOS_DFU_REVERTFACTORY request in both DFU mode and application mode
                    result = dfu_usb_vendor_requests(ep0_out, ep0_in, &sp, dfuInterface, INTERFACE_NUMBER_DFU);
                    break;

                case USB_BMREQ_H2D_CLASS_INT:
                case USB_BMREQ_D2H_CLASS_INT:
                {
                    unsigned interfaceNum = (sp.wIndex & 0xff);
                    unsigned dfu_if = (dfu_is_mode_active()) ? 0 : INTERFACE_NUMBER_DFU;

                    if (interfaceNum == dfu_if)
                    {
                        /* Optional: If running in application mode, notify here entry to DFU mode to stop and operation as needed */

                        result = dfu_usb_class_int_requests(ep0_out, ep0_in, &sp, dfuInterface);
                    }
                    break;
                }

            }

            /* Returns  XUD_RES_OKAY if handled okay,
             *          XUD_RES_ERR if request was not handled (i.e. STALLed),
             *          XUD_RES_UPDATE if USB Reset or suspend/resume has occurred*/
            if(result == XUD_RES_ERR)
            {
                if (!dfu_is_mode_active())
                {
                    result = USB_StandardRequests(ep0_out, ep0_in, devDesc,
                                sizeof(devDesc), cfgDesc, sizeof(cfgDesc),
                                NULL, 0, NULL, 0, stringDescriptors, sizeof(stringDescriptors)/sizeof(stringDescriptors[0]),
                                &sp, usbBusSpeed);
                }
                else
                {
                    /* Running in DFU mode - always return same descs for DFU whether HS or FS */
                    result = USB_StandardRequests(ep0_out, ep0_in,
                        (unsigned char*)&DFUdevDesc, sizeof(DFUdevDesc),
                        (unsigned char*)&DFUcfgDesc, sizeof(DFUcfgDesc),
                        NULL, 0, /* Used same descriptors for full and high-speed */
                        NULL, 0,
                        stringDescriptors, sizeof(stringDescriptors)/sizeof(stringDescriptors[0]),
                        &sp, usbBusSpeed);
                }
            }

        }

        /* USB bus change detected, */
        if(result == XUD_RES_UPDATE)
        {
            XUD_BusState_t busState = XUD_GetBusState(ep0_out, &ep0_in);

            if(busState == XUD_BUS_RESET)
            {
                /* Reset EP and get new bus speed */
                usbBusSpeed = XUD_ResetEndpoint(ep0_out, &ep0_in);

                if(g_currentConfig)
                {
                    dfu_usb_clear_configured_state();
                    g_currentConfig = 0;
                }
                
                dfu_process_reset_state(dfuInterface);
            }
            else if(busState == XUD_BUS_SUSPEND)
            {
                /* Perform suspend actions */

                /* Acknowledge back to XUD letting it know we've handled suspend */
                XUD_AckBusState(ep0_out, &ep0_in);
            }
            else if(busState == XUD_BUS_RESUME)
            {
                /* Perform resume actions */

                /* Acknowledge back to XUD letting it know we've handled resume */
                XUD_AckBusState(ep0_out, &ep0_in);
            }
        }
    }
}
