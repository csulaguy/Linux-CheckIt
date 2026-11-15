CC ?= gcc
CFLAGS = -m32 -march=i486 -mtune=i486 -O2 -fno-pic -fno-pie -fno-builtin -fno-stack-protector -fcf-protection=none \
         -fno-omit-frame-pointer -fno-asynchronous-unwind-tables -fno-unwind-tables -ffreestanding \
         -Wall -Wextra -Wno-unused-parameter -Wno-unused-variable -Wno-maybe-uninitialized
LDFLAGS = -m32 -static -no-pie -nostdlib -Wl,--build-id=none -Wl,-z,noexecstack -Wl,-e,_start
OBJ = src/start.o src/runtime.o src/bench.o src/ui.o src/conf.o src/hw.o src/iob.o src/main.o
all: checkit-linux
checkit-linux: $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $(OBJ)
src/%.o: src/%.c src/checkit.h
	$(CC) $(CFLAGS) -c -o $@ $<
src/start.o: src/start.S
	$(CC) -m32 -c -o $@ $<
clean:
	rm -f $(OBJ) checkit-linux
.PHONY: all clean
