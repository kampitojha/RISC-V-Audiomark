# Tools
CC = riscv64-unknown-elf-gcc
CFLAGS = -O2 -march=rv64gcv -mabi=lp64d -Isrc
# Note: rv64gcv includes vector extension (v). 

SRCS = src/q15_axpy.c src/main.c
OBJS = $(SRCS:.c=.o)
TARGET = q15_axpy.elf

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	spike pk $(TARGET)
