CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

baseball95: baseball.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL="/path/to/Baseball.dll"
install: baseball95
	install -Dm755 baseball95 $(DESTDIR)$(PREFIX)/bin/baseball95
	install -Dm644 baseball95.xml $(DESTDIR)$(XSCONF)/baseball95.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-baseball/Baseball.dll; fi

clean:
	rm -f baseball95
