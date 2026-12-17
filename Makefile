dcbver: dcbver.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

.PHONY: clean dbver dcbver.c
clean:
	rm -f dcbver
