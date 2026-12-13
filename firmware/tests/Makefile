COMP := ../components/clippy_mount
EX := ../../tools/examples/brc-tee-0142.json
CFLAGS := -std=c11 -Wall -Wextra -Werror -O1 -I. -I$(COMP)/include

test: host_test
	./host_test $$(python3 ../../tools/passport.py encode $(EX)) "https://clippy.wear/p#$$(python3 ../../tools/passport.py qr $(EX))"

host_test: host_test.c $(COMP)/passport.c
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f host_test
.PHONY: test clean
