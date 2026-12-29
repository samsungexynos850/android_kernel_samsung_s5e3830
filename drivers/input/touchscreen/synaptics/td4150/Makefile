#
# Makefile for the Synaptics TCM touchscreen driver.
#

TARGET = synaptics_tcm_td4150

$(TARGET)-y := synaptics_tcm_core.o synaptics_tcm_touch.o synaptics_tcm_spi.o synaptics_tcm_zeroflash.o \
	       synaptics_tcm_sec_fn.o synaptics_tcm_sec_fn_test.o

ifneq ($(CONFIG_SAMSUNG_PRODUCT_SHIP), y)
$(TARGET)-$(CONFIG_TOUCHSCREEN_SYNAPTICS_TCM_DEVICE) += synaptics_tcm_device.o
$(TARGET)-$(CONFIG_TOUCHSCREEN_SYNAPTICS_TCM_TESTING) += synaptics_tcm_testing.o
endif

obj-$(CONFIG_TOUCHSCREEN_SYNAPTICS_TCM) += $(TARGET).o

ccflags-y += -Wformat
