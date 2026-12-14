.POSIX:

CONFIGFILE = config.mk
include $(CONFIGFILE)

OBJ =\
	kvmd.o\
	client.o\
	input_device.o\
	output_device.o\
	protocol.o\
	server.o\
	util.o

HDR =\
	common.h


ALL_CPPFLAGS = $(CPPFLAGS) $(FUZZED_CPPFLAGS)
ALL_CFLAGS   = $(CFLAGS)   $(FUZZED_CFLAGS)
ALL_LDFLAGS  = $(LDFLAGS)  $(FUZZED_LDFLAGS)


all: kvmd
$(OBJ): $(HDR)

.c.o:
	$(CC) -c -o $@ $< $(ALL_CFLAGS) $(GOV_CFLAGS) $(ALL_CPPFLAGS) $(GOV_CPPFLAGS)

kvmd: $(OBJ)
	$(CC) -o $@ $(OBJ) $(ALL_LDFLAGS) $(COV_LDFLAGS)

install: kvmd
	mkdir -p -- "$(DESTDIR)$(PREFIX)/bin"
	mkdir -p -- "$(DESTDIR)$(MANPREFIX)/man1/"
	cp -- kvmd "$(DESTDIR)$(PREFIX)/bin/"
	cp -- kvmd.1 "$(DESTDIR)$(MANPREFIX)/man1/"

uninstall:
	-rm -f -- "$(DESTDIR)$(PREFIX)/bin/kvmd"
	-rm -f -- "$(DESTDIR)$(MANPREFIX)/man1/kvmd.1"

clean:
	-rm -f -- *.o *.a *.lo *.su *.so *.so.* *.gch
	-rm -f -- *.gcov *.gcno *.gcda *.t *.to *.f *.fo
	-rm -f -- kvmd

.SUFFIXES:
.SUFFIXES: .o .c

.PHONY: all install uninstall clean
