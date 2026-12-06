all : test

CFLAGS:=-I../rawdraw -Os
LDFLAGS:=-lX11

test : test.c
	gcc -o $@ $^ $(CFLAGS) $(LDFLAGS)

clean :
	rm -rf .o *~ test

