SOURCES = src/dcbver.c src/file_io.c src/engines/dcb.c src/engines/div.c \
          src/engines/gemix.c src/engines/divgo.c
PYTHON ?= python3
PROGRAM = dcbver$(EXEEXT)

TARGET_TRIPLE := $(shell $(CC) $(CFLAGS) -dumpmachine)
ifneq ($(findstring -linux,$(TARGET_TRIPLE))$(findstring -mingw,$(TARGET_TRIPLE)),)
LDFLAGS ?= -static
endif

$(PROGRAM): $(SOURCES) src/dcbver.h
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) $(LDFLAGS) -o $@ $(SOURCES) $(LDLIBS)

.PHONY: clean test
clean:
	rm -f $(PROGRAM)

test: $(PROGRAM)
	DCBVER_TEST_SAMPLES="$(TEST_SAMPLES)" $(PYTHON) tests/test_detectors.py
