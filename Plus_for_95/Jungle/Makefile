CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
XSCONF ?= /usr/share/xscreensaver/config

jungle95: jungle.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) -lX11

# sudo make install DLL=/path/to/Jungle.dll
install: jungle95
	install -Dm755 jungle95 $(DESTDIR)$(PREFIX)/bin/jungle95
	install -Dm644 jungle95.xml $(DESTDIR)$(XSCONF)/jungle95.xml
	if [ -n "$(DLL)" ]; then install -Dm644 "$(DLL)" $(DESTDIR)$(PREFIX)/share/xscreensaver-jungle/Jungle.dll; fi

clean:
	rm -f jungle95
