CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2
CFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
SRC = src/main.c

ifeq ($(OS),Windows_NT)
TARGET = grades.exe
PYTHON ?= python
else
TARGET = grades
PYTHON ?= python3
endif

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $(SRC)

test: $(TARGET)
	$(PYTHON) tests/test.py

clean:
	rm -f $(TARGET) *.o
	rm -rf tests/__pycache__ .tmp

.PHONY: all test clean
