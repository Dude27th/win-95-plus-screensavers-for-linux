CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

inside95: inside.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL="/path/to/Inside your Computer.dll"
install: inside95
	install -Dm755 inside95 $(DESTDIR)$(PREFIX)/bin/inside95
	install -Dm644 inside95.xml $(DESTDIR)$(XSCONF)/inside95.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-inside/inside.dll; fi

clean:
	rm -f inside95
