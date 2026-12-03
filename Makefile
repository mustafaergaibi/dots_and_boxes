CC     = gcc
CFLAGS = -Wall -Wextra -g -pthread -I.
LDFLAGS = -pthread

OBJS = main.o game.o board.o display.o input.o bot.o net.o netgame.o mailbox.o

# test_bot is only built once tests/test_bot.c exists (Mustafa's part)
TESTS = test_board test_mailbox
ifneq ($(wildcard tests/test_bot.c),)
TESTS += test_bot
endif

.PHONY: all test clean

all: dots

dots: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

main.o:    main.c game.h bot.h display.h input.h net.h netgame.h
game.o:    game.c game.h board.h bot.h display.h input.h
board.o:   board.c board.h
display.o: display.c display.h board.h
input.o:   input.c input.h
bot.o:     bot.c bot.h board.h
net.o:     net.c net.h
netgame.o: netgame.c netgame.h board.h display.h input.h mailbox.h net.h
mailbox.o: mailbox.c mailbox.h net.h

test_board: tests/test_board.c board.c board.h
	$(CC) $(CFLAGS) tests/test_board.c board.c -o $@

test_bot: tests/test_bot.c bot.c board.c bot.h board.h
	$(CC) $(CFLAGS) tests/test_bot.c bot.c board.c -o $@

test_mailbox: tests/test_mailbox.c mailbox.c net.c mailbox.h net.h
	$(CC) $(CFLAGS) tests/test_mailbox.c mailbox.c net.c -o $@ $(LDFLAGS)

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

clean:
	rm -f *.o dots test_board test_bot test_mailbox
