cmake_minimum_required(VERSION 3.21)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(usb)

# target: choose the target platform
set(APP_HW_TARGET src/XK_VOICE_L71.xn)

set(APP_DEPENDENT_MODULES lib_dfu "lib_device_control(develop)" "humphrey-xmos/lib_xud(feature/composite-desc)")

set(APP_INCLUDES src ../shared)

set(COMPILER_FLAGS
  -O2
  -g
  -lquadflash
  -report
  -Wall
  -Wextra
  -Wconversion
  -Wdiv-by-zero
  -Wfloat-equal
  -Wsign-compare
)

set(APP_COMPILER_FLAGS_factory  ${COMPILER_FLAGS} -DDFU_BCD_DEVICE=0x0101)
set(APP_COMPILER_FLAGS_update   ${COMPILER_FLAGS} -DDFU_BCD_DEVICE=0x0200)

set(XMOS_SANDBOX_DIR        ${CMAKE_CURRENT_LIST_DIR}/../../../..)

XMOS_REGISTER_APP()
