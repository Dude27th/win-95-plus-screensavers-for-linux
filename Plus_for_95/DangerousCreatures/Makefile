CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

dangerouscreatures95: dangerouscreatures.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL="/path/to/Dangerous Creatures.dll"
install: dangerouscreatures95
	install -Dm755 dangerouscreatures95 $(DESTDIR)$(PREFIX)/bin/dangerouscreatures95
	install -Dm644 dangerouscreatures95.xml $(DESTDIR)$(XSCONF)/dangerouscreatures95.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-dangerouscreatures/DangerousCreatures.dll; fi

clean:
	rm -f dangerouscreatures95
