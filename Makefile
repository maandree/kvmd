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
	common.h\
	bitset.h\
	debug.h\
	list.h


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
	mkdir -p -- "$(DESTDIR)$(MANPREFIX)/man8/"
	cp -- kvmd "$(DESTDIR)$(PREFIX)/bin/"
	cp -- kvmd.8 "$(DESTDIR)$(MANPREFIX)/man8/"

uninstall:
	-rm -f -- "$(DESTDIR)$(PREFIX)/bin/kvmd"
	-rm -f -- "$(DESTDIR)$(MANPREFIX)/man8/kvmd.8"

clean:
	-rm -f -- *.o *.a *.lo *.su *.so *.so.* *.gch
	-rm -f -- *.gcov *.gcno *.gcda *.t *.to *.f *.fo
	-rm -f -- kvmd

.SUFFIXES:
.SUFFIXES: .o .c

.PHONY: all install uninstall clean
