
# Makefile for ag-wifi-driver examples

# Userspace Tools
CC = gcc
CFLAGS = -Wall -g
INCLUDES = -I./linux-src/include/uapi
LIBS = -lnl-3 -lnl-genl-3 -I/usr/include/libnl3

# Kernel Module
# Point KDIR to your kernel build directory. 
# Inside QEMU or on a dev machine, this is usually /lib/modules/$(uname -r)/build
KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)
obj-m += simple_mac80211.o

all: wifi_scan simple_mac80211

wifi_scan: wifi_scan.c
	$(CC) $(CFLAGS) $(INCLUDES) -o wifi_scan wifi_scan.c $(LIBS)

simple_mac80211:
	make -C $(KDIR) M=$(PWD) modules

clean:
	rm -f wifi_scan
	make -C $(KDIR) M=$(PWD) clean

