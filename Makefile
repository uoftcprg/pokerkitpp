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
BENCHMARK_DIR = benchmark
BENCHMARK_SRCS = $(wildcard $(BENCHMARK_DIR)/*.cpp)
BENCHMARK_NAMES = $(BENCHMARK_SRCS:.cpp=)
OMPEVAL_DIR = lib/OMPEval
OMPEVAL_NAME = ompeval
OMPEVAL_CXXFLAGS = -msse4.2 -pthread -isystem $(OMPEVAL_DIR)
OMPEVAL_LDLIBS = $(OMPEVAL_DIR)/lib/ompeval.a
OMPEVAL_BENCHMARK_NAMES = $(BENCHMARK_DIR)/equity $(BENCHMARK_DIR)/evaluation

.PHONY: all
all: $(NAME)

$(NAME): $(OBJS)
	$(AR) $(ARFLAGS) $@ $^

.PHONY: test
test: $(TESTS)

.PHONY: $(TESTS)
$(TESTS): %: $(NAME) $(TEST_DIR)/%
	$(TEST_DIR)/$@

.PHONY: benchmark
benchmark: $(BENCHMARK_NAMES)

$(BENCHMARK_NAMES): $(NAME)

$(OMPEVAL_BENCHMARK_NAMES): %: %.cpp $(NAME) | $(OMPEVAL_NAME)
	$(CXX) $(CXXFLAGS) $(OMPEVAL_CXXFLAGS) $< $(LDLIBS) $(OMPEVAL_LDLIBS) -o $@

.PHONY: $(OMPEVAL_NAME)
$(OMPEVAL_NAME):
	cd $(OMPEVAL_DIR) && $(MAKE) SSE4=1

.PHONY: clean
clean:
	$(RM) $(OBJS) $(NAME) $(TEST_OBJS) $(TEST_NAMES) $(BENCHMARK_NAMES)
