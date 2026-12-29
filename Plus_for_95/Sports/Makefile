CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

sports95: sports.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL="/path/to/Sports.dll"
install: sports95
	install -Dm755 sports95 $(DESTDIR)$(PREFIX)/bin/sports95
	install -Dm644 sports95.xml $(DESTDIR)$(XSCONF)/sports95.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-sports/Sports.dll; fi

clean:
	rm -f sports95
