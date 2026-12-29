#
# Makefile for the Novatek NT36xxx touchscreen driver.
#

TARGET = novatek_ts_nt36525

$(TARGET)-y := nt36xxx.o nt36xxx_fw_update.o nt36xxx_ext_proc.o nt36xxx_mp_ctrlram.o nt36xxx_sec_fn.o

obj-$(CONFIG_TOUCHSCREEN_NOVATEK_NT36525_SPI) += $(TARGET).o

ccflags-y += -Wformat
