CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

travel95: travel.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL="/path/to/Travel.dll"
install: travel95
	install -Dm755 travel95 $(DESTDIR)$(PREFIX)/bin/travel95
	install -Dm644 travel95.xml $(DESTDIR)$(XSCONF)/travel95.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-travel/Travel.dll; fi

clean:
	rm -f travel95
