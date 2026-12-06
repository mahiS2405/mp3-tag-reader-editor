CC       := gcc
CFLAGS   := -Wall -Wextra -std=c11
TARGET   := mp3_tag_reader
SRCS     := main.c view.c edit.c
OBJS     := $(SRCS:.c=.o)

TEST_BIN  := test_mp3_tagger
TEST_SRCS := tests/test_mp3_tagger.c view.c edit.c

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TARGET)
	$(CC) $(CFLAGS) -I. -o $(TEST_BIN) $(TEST_SRCS)
	./$(TEST_BIN)
	@rm -f $(TEST_BIN)
	@sh tests/test_cli.sh

clean:
	rm -f $(OBJS) $(TARGET) $(TEST_BIN) a.out *.exe
