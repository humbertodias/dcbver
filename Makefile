SOURCES = src/dcbver.c src/file_io.c src/engines/dcb.c src/engines/div.c \
          src/engines/gemix.c src/engines/divgo.c

dcbver: $(SOURCES) src/dcbver.h
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) $(LDFLAGS) -o $@ $(SOURCES) $(LDLIBS)

.PHONY: clean
clean:
	rm -f dcbver
