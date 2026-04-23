CXX := g++
CXXFLAGS := -std=c++17 -O3 -Wall -Wextra -Wpedantic -pthread -Iinclude
LDFLAGS := -pthread
BUILD_DIR := build
TARGET := $(BUILD_DIR)/thermacad

SOURCES := \
	src/main.cpp \
	src/Json.cpp \
	src/CsvParser.cpp \
	src/InputParser.cpp \
	src/Parallel.cpp \
	src/PCBModel.cpp \
	src/CoolingModel.cpp \
	src/ThermalGrid.cpp \
	src/FEMSolver.cpp \
	src/Optimizer.cpp \
	src/Benchmark.cpp \
	src/ReportWriter.cpp

OBJECTS := $(SOURCES:src/%.cpp=$(BUILD_DIR)/%.o)

.PHONY: all clean run-demo smoke

all: $(TARGET)

$(TARGET): $(OBJECTS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(OBJECTS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run-demo: $(TARGET)
	./$(TARGET) --config data/configs/full_system_demo.json --output outputs/full_system_report.json --threads 4

smoke: $(TARGET)
	python3 scripts/verify_report.py outputs/full_system_report.json

clean:
	rm -rf $(BUILD_DIR)

