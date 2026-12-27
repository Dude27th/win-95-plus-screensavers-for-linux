CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

mystery95: mystery.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL=/path/to/MYSTERY.DLL
install: mystery95
	install -Dm755 mystery95 $(DESTDIR)$(PREFIX)/bin/mystery95
	install -Dm644 mystery95.xml $(DESTDIR)$(XSCONF)/mystery95.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-mystery/MYSTERY.DLL; fi

clean:
	rm -f mystery95
