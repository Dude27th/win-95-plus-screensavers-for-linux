CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

spacestation98: spacestation.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL="/path/to/Space.dll"
install: spacestation98
	install -Dm755 spacestation98 $(DESTDIR)$(PREFIX)/bin/spacestation98
	install -Dm644 spacestation98.xml $(DESTDIR)$(XSCONF)/spacestation98.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-spacestation/Space.dll; fi

clean:
	rm -f spacestation98
