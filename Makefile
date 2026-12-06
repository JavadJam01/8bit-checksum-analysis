CC = gcc
CFLAGS = -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude

TARGET = checksum_analysis
TEST_BIN = test_checksums

USERNAMES ?= data/xato-net-10-million-usernames-dup.txt
PASSWORDS ?= data/xato-net-10-million-passwords-dup.txt
OUT_DIR ?= results

USERNAMES_URL = https://raw.githubusercontent.com/danielmiessler/SecLists/master/Usernames/xato-net-10-million-usernames-dup.txt
PASSWORDS_URL = https://raw.githubusercontent.com/danielmiessler/SecLists/master/Passwords/Common-Credentials/xato-net-10-million-passwords-dup.txt

.PHONY: all test run download clean

all: $(TARGET)

$(TARGET): src/main.c src/checksums.c include/checksums.h
	$(CC) $(CFLAGS) src/main.c src/checksums.c -o $(TARGET)

$(TEST_BIN): tests/test_checksums.c src/checksums.c include/checksums.h
	$(CC) $(CFLAGS) tests/test_checksums.c src/checksums.c -o $(TEST_BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

download:
	mkdir -p data
	curl -fSL -o data/xato-net-10-million-usernames-dup.txt "$(USERNAMES_URL)"
	curl -fSL -o data/xato-net-10-million-passwords-dup.txt "$(PASSWORDS_URL)"

run: $(TARGET)
	./$(TARGET) "$(USERNAMES)" "$(PASSWORDS)" "$(OUT_DIR)"

clean:
	rm -f $(TARGET) $(TEST_BIN)
