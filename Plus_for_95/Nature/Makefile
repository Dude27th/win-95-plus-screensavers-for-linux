CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

nature95: nature.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL="/path/to/Nature.dll"
install: nature95
	install -Dm755 nature95 $(DESTDIR)$(PREFIX)/bin/nature95
	install -Dm644 nature95.xml $(DESTDIR)$(XSCONF)/nature95.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-nature/Nature.dll; fi

clean:
	rm -f nature95
