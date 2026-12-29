#
# Makefile for the Himax HX83112A touchscreen driver.
#

TARGET = himax_hx83112a

$(TARGET)-y := himax_platform.o himax_common.o himax_ic_incell_core.o himax_ic_HX83112.o
$(TARGET)-$(CONFIG_TOUCHSCREEN_HIMAX_HX83112A_DEBUG) += himax_debug.o
$(TARGET)-$(CONFIG_TOUCHSCREEN_HIMAX_HX83112A_INSPECT) += himax_inspection.o

obj-$(CONFIG_TOUCHSCREEN_HIMAX_HX83112A) += $(TARGET).o

ccflags-y += -Wformat
