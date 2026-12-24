# ЛР4: сборка и запуск
# make            - собрать task1, task2, task3 в папку build/
# make bench      - собрать замер Google Benchmark (нужен libbenchmark-dev)
# make task1 / task2 / task3 / runbench - собрать и запустить
# make clean      - удалить build/
 
CXX      = g++
CXXFLAGS = -std=c++20 -O2 -Wall -pthread
BUILD    = build
 
all: $(BUILD)/task1 $(BUILD)/task2 $(BUILD)/task3
 
# папка для программ (имена task1..3 заняты папками с исходниками)
$(BUILD):
	mkdir -p $(BUILD)
 
$(BUILD)/task1: task1/main.cpp task1/sync_primitives.h | $(BUILD)
	$(CXX) $(CXXFLAGS) task1/main.cpp -o $@
 
$(BUILD)/task2: task2/main.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) task2/main.cpp -o $@
 
$(BUILD)/task3: task3/main.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) task3/main.cpp -o $@
 
bench: $(BUILD)/bench_task1
 
$(BUILD)/bench_task1: bench/bench_task1.cpp task1/sync_primitives.h | $(BUILD)
	$(CXX) $(CXXFLAGS) bench/bench_task1.cpp -lbenchmark -o $@
 
# запуск; аргументы можно поменять: make run1 ARGS="5 15"
task1: $(BUILD)/task1
	./$(BUILD)/task1 $(ARGS)
 
task2: $(BUILD)/task2
	./$(BUILD)/task2
 
task3: $(BUILD)/task3
	./$(BUILD)/task3 $(ARGS)
 
runbench: $(BUILD)/bench_task1
	./$(BUILD)/bench_task1
 
clean:
	rm -rf $(BUILD)
 
.PHONY: all bench run1 run2 run3 runbench clean
 