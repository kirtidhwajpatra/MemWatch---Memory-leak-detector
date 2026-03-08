CC = gcc
CFLAGS = -Wall -Wextra -Iinclude -O2 -g

# OS-specific flags
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
    LDFLAGS = -shared -fPIC -ldl -pthread
    TARGET = memwatch.so
    CC = gcc
else ifeq ($(UNAME_S),Darwin)
    LDFLAGS = -dynamiclib -ldl -pthread
    CFLAGS += -fPIC
    TARGET = memwatch.dylib
    CC = clang
else
    $(error Unsupported OS: $(UNAME_S))
endif

SRCS = src/memwatch.c src/tracker.c src/hashmap.c src/report.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET) test_program

$(TARGET): $(OBJS)
	$(CC) -o $@ $(OBJS) $(LDFLAGS)

test_program: tests/leak_test.c
	$(CC) -g -o $@ $<

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) test_program

.PHONY: all clean
