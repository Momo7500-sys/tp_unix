obj-m += tsulab.o
tsulab-objs := kernel_wrapper.o logic.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

CXX := g++
CXXFLAGS := -O2 -Wall -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -nostdlib -fno-builtin -I$(PWD)

ifeq ($(shell uname -m),x86_64)
CXXFLAGS += -mno-red-zone -mcmodel=kernel
endif

all: logic.o
	$(MAKE) -C $(KDIR) M=$(PWD) modules

logic.o: logic.cpp logic.hpp
	$(CXX) $(CXXFLAGS) -c logic.cpp -o logic.o

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f logic.o
