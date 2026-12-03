# Dots and Boxes (CMPS 241 Course Project)

Two-player console Dots and Boxes in C, on a 4x5 grid of boxes (5x6 dots).

Team: Mustafa Ergaibi, Ramez Haswa

## Build and run
    make            # builds ./dots
    ./dots          # play
    make test       # runs the board, bot and mailbox tests
    make clean

Enter a move as four numbers: row and column of the first dot, then of the
second dot. Example: `0 4 0 3`. Completing a box gives you another turn.

At start, choose a mode: 1) two players, 2) against the bot (you are A and
move first), 3) over the network (host plays A, the one who joins plays B,
port 5000).

## Files
- board.h / board.c     - board data, move validation, box completion, scores
- game.h / game.c       - turn loop, extra turn on box completion, winner
- display.h / display.c - prints the board and scores
- input.h / input.c     - reads and parses a move line (fgets + sscanf)
- main.c                - mode menu, then starts the game
- bot.h / bot.c         - the bot: double-dealing, capture, safe line, smallest sacrifice
- net.h / net.c         - TCP sockets: host, join, send/receive one move per line
- netgame.h / netgame.c - network game loop
- mailbox.h / mailbox.c - receiver thread + queue protected by a mutex and condition variable
- tests/test_bot.c      - 1000 games vs a random player + fixed positions
- tests/test_mailbox.c  - tests for the mailbox
- tests/test_board.c    - unit tests for board.c
- tests/full_game.txt   - every move of a full game, for testing:
      ./dots < tests/full_game.txt
      valgrind --leak-check=full ./dots < tests/full_game.txt > /dev/null
