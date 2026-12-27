CXX = g++
CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -pthread \
	-Icommon \
	-Itask1/include \
	-Itask2 \
	-Itask3

BENCHFLAGS = -lbenchmark

BUILD_DIR = build
TARGET = app
BENCH_TARGET = race_bench

SRCS = \
	main.cpp \
	common/stopwatch.cpp \
	common/input.cpp \
	task1/src/race.cpp \
	task1/src/task1Main.cpp \
	task2/employees.cpp \
	task2/task2Main.cpp \
	task3/banker.cpp \
	task3/task3Main.cpp

OBJS = $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SRCS))

BENCH_SRCS = \
	task1/src/bench_main.cpp \
	task1/src/race.cpp \
	common/stopwatch.cpp \
	common/input.cpp

BENCH_OBJS = $(patsubst %.cpp,$(BUILD_DIR)/bench/%.o,$(BENCH_SRCS))

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS)

bench: $(BENCH_TARGET)

$(BENCH_TARGET): $(BENCH_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(BENCH_OBJS) $(BENCHFLAGS)
	
$(BUILD_DIR)/bench/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR) $(TARGET) $(BENCH_TARGET)

.PHONY: all bench clean