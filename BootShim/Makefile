ARCH              = arm64
TARGET            = aarch64-linux-gnu
CC                = clang
CFLAGS            = --target=$(TARGET)
OBJCOPY           = llvm-objcopy

# liuqin bring-up: build the diagnostic shim instead of the production one.
# PROBE_RESET=1 paints the top of the scan-out buffer white, waits, then issues
# PSCI SYSTEM_RESET -- a self-reboot proves this code actually ran.
PROBE_FLAGS = -DPROBE_RESET=0 -DPROBE_HOLD_S=3 -DPROBE_DELAY_S=8 -DFB_BASE=0xB8000000 -DFB_FILL=0x400000

all: BootShim.elf BootShim.bin

BootShim.bin: BootShim.elf
	$(OBJCOPY) -O binary $< $@

BootShim.elf: BootShimProbe.S
	$(CC) ${CFLAGS} -c $< -o $@ \
	  -DREQUIRES_KERNEL_HEADER=$(REQUIRES_KERNEL_HEADER) \
	  -DFD_BASE=$(FD_BASE) -DFD_SIZE=$(FD_SIZE) $(PROBE_FLAGS)
