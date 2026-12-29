CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

leonardo95: leonardo.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL="/path/to/Leonardo da Vinci.dll"
install: leonardo95
	install -Dm755 leonardo95 $(DESTDIR)$(PREFIX)/bin/leonardo95
	install -Dm644 leonardo95.xml $(DESTDIR)$(XSCONF)/leonardo95.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-leonardo/LeonardoDaVinci.dll; fi

clean:
	rm -f leonardo95
