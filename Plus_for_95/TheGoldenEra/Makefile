CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

goldenera95: goldenera.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL="/path/to/The Golden Era.dll"
install: goldenera95
	install -Dm755 goldenera95 $(DESTDIR)$(PREFIX)/bin/goldenera95
	install -Dm644 goldenera95.xml $(DESTDIR)$(XSCONF)/goldenera95.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-goldenera/TheGoldenEra.dll; fi

clean:
	rm -f goldenera95
