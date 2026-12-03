#
# This is a project Makefile. It is assumed the directory this Makefile resides in is a
# project subdirectory.
#

PROJECT_NAME := xiaozhi_wb2
PROJECT_PATH := $(abspath .)
PROJECT_BOARD := evb
export PROJECT_PATH PROJECT_BOARD

-include ./proj_config.mk

ifeq ($(origin BL60X_SDK_PATH), undefined)
BL60X_SDK_PATH_GUESS ?= $(shell pwd)
BL60X_SDK_PATH ?= $(BL60X_SDK_PATH_GUESS)/../../..
$(info ****** Please SET BL60X_SDK_PATH ******)
$(info ****** Trying SDK PATH [$(BL60X_SDK_PATH)])
endif

# Build files and build_out/ live here in vendor/; the project code is in
# ../user. Each directory below user/ holds one bouffalo.mk (component named
# after the directory); user/bouffalo.mk builds main.c (component "user").
EXTRA_COMPONENT_DIRS := $(abspath $(PROJECT_PATH)/../user)

COMPONENTS_NETWORK := dns_server
COMPONENTS_BLSYS   := bltime blfdt blmtd bloop looprt loopset
COMPONENTS_VFS     := romfs

INCLUDE_COMPONENTS += easyflash4
INCLUDE_COMPONENTS += freertos_riscv_ram
INCLUDE_COMPONENTS += bl602 bl602_std
INCLUDE_COMPONENTS += cli vfs yloop utils blog blog_testc newlibc
# Network
INCLUDE_COMPONENTS += lwip lwip_dhcpd http-parser
# WIFI
INCLUDE_COMPONENTS += wifi wifi_manager wpa_supplicant wifi_hosal hosal blcrypto_suite
# MQTT (plain TCP). axk_tls and mbedtls_lts are link dependencies of the
# SDK tcp_transport/axk_mqtt libraries, not used by the project code.
INCLUDE_COMPONENTS += axk_common tcp_transport axk_tls axk_mqtt mbedtls_lts
# BLE
INCLUDE_COMPONENTS += rfparam_adapter_tmp
INCLUDE_COMPONENTS += bl_os_adapter cjson
INCLUDE_COMPONENTS += blecontroller_602_std blestack

INCLUDE_COMPONENTS += $(COMPONENTS_NETWORK)
INCLUDE_COMPONENTS += $(COMPONENTS_BLSYS)
INCLUDE_COMPONENTS += $(COMPONENTS_VFS)

# project components
INCLUDE_COMPONENTS += user
INCLUDE_COMPONENTS += application
INCLUDE_COMPONENTS += middleware
INCLUDE_COMPONENTS += hardware
INCLUDE_COMPONENTS += third_party

LOG_ENABLED_COMPONENTS:=blog_testc hosal loopset looprt bloop

# SDK log on UART0 TX GPIO16 at 115200; run `make clean` after changing (make does not track CPPFLAGS)
CPPFLAGS += -DCUSTOM_LOG_IO=1 -DCUSTOM_LOG_TX_IO=16 -DCUSTOM_LOG_RX_IO=7 -DCUSTOM_LOG_RX_BAUD=115200
include $(BL60X_SDK_PATH)/make_scripts_riscv/project.mk
