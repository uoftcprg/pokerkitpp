ARFLAGS = rcv
CXX = g++
CXXFLAGS = -mbmi -mbmi2 -mpopcnt -std=c++26 -O3 -Wall -Wextra -Wpedantic -Iinclude
LDLIBS = -Llib -lpokerkit
DIR = src
SRCS = $(wildcard $(DIR)/*.cpp)
OBJS = $(SRCS:.cpp=.o)
NAME = lib/libpokerkit.a
TEST_DIR = test
TEST_SRCS = $(wildcard $(TEST_DIR)/*.cpp)
TEST_NAMES = $(TEST_SRCS:.cpp=)
TESTS = $(TEST_NAMES:$(TEST_DIR)/%=%)

.PHONY: all
all: $(NAME)

$(NAME): $(OBJS)
	$(AR) $(ARFLAGS) $@ $^

.PHONY: test
test: $(TESTS)

.PHONY: $(TESTS)
$(TESTS): %: $(NAME) $(TEST_DIR)/%
	$(TEST_DIR)/$@

.PHONY: clean
clean:
	$(RM) $(OBJS) $(NAME) $(TEST_OBJS) $(TEST_NAMES)
