CC       ?= gcc
CFLAGS   := -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude
SANFLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer -g -O1

BUILD_DIR := build
TARGET    := $(BUILD_DIR)/inverted_search
TEST_BIN  := $(BUILD_DIR)/test_inverted_search
SAN_BIN   := $(BUILD_DIR)/test_inverted_search_san

LIB_SRCS  := src/file_list.c src/database.c src/search.c src/persistence.c
APP_SRCS  := $(LIB_SRCS) src/main.c
APP_OBJS  := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(APP_SRCS))
TEST_SRCS := $(LIB_SRCS) tests/test_inverted_search.c

SAMPLE_FILES := sample_data/file1.txt sample_data/file2.txt sample_data/file3.txt

.PHONY: all run test sanitize clean

all: $(TARGET)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.c include/inverted_search.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(APP_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

run: $(TARGET)
	./$(TARGET) $(SAMPLE_FILES)

$(TEST_BIN): $(TEST_SRCS) include/inverted_search.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(TEST_SRCS) -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

$(SAN_BIN): $(TEST_SRCS) include/inverted_search.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SANFLAGS) $(TEST_SRCS) -o $@

sanitize: $(SAN_BIN)
	./$(SAN_BIN)

clean:
	rm -rf $(BUILD_DIR)
