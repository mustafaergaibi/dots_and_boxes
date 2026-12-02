CC     = gcc
CFLAGS = -Wall -Wextra -g -I.

OBJS = main.o game.o board.o display.o input.o bot.o

# test_bot is only built once tests/test_bot.c exists (Mustafa's part)
TESTS = test_board
ifneq ($(wildcard tests/test_bot.c),)
TESTS += test_bot
endif

.PHONY: all test clean

all: dots

dots: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

main.o:    main.c game.h bot.h display.h input.h
game.o:    game.c game.h board.h bot.h display.h input.h
board.o:   board.c board.h
display.o: display.c display.h board.h
input.o:   input.c input.h
bot.o:     bot.c bot.h board.h

test_board: tests/test_board.c board.c board.h
	$(CC) $(CFLAGS) tests/test_board.c board.c -o $@

test_bot: tests/test_bot.c bot.c board.c bot.h board.h
	$(CC) $(CFLAGS) tests/test_bot.c bot.c board.c -o $@

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

clean:
	rm -f *.o dots test_board test_bot
