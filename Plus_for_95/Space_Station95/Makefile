CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

spacestation95: spacestation.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL="/path/to/Space.dll"
install: spacestation95
	install -Dm755 spacestation95 $(DESTDIR)$(PREFIX)/bin/spacestation95
	install -Dm644 spacestation95.xml $(DESTDIR)$(XSCONF)/spacestation95.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-spacestation/Space.dll; fi

clean:
	rm -f spacestation95
