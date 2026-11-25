# Build ứng dụng và các bộ kiểm thử độc lập.
#   make          build POS + các chương trình test
#   make test     chạy lần lượt tất cả test_*.cpp
#   make demo     chạy demo tự động thông qua menu số trong data/demo_script.txt
#   make clean    xóa file build
CXX      = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -g -Iinclude -Itests
BUILD    = build

CORE_SRC = $(filter-out src/main.cpp,$(wildcard src/*.cpp))
CORE_OBJ = $(patsubst src/%.cpp,$(BUILD)/%.o,$(CORE_SRC))
TEST_SRC = $(filter-out tests/test_utils.cpp,$(wildcard tests/test_*.cpp))
TEST_BINS = $(patsubst tests/%.cpp,$(BUILD)/%,$(TEST_SRC))

.PHONY: all test demo clean
all: $(BUILD)/pos_app $(TEST_BINS)

$(BUILD)/%.o: src/%.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/main.o: src/main.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/tests/%.o: tests/%.cpp
	@mkdir -p $(BUILD)/tests
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/pos_app: $(CORE_OBJ) $(BUILD)/main.o
	$(CXX) $^ -o $@

$(BUILD)/test_%: $(BUILD)/tests/test_%.o $(BUILD)/tests/test_utils.o $(CORE_OBJ)
	$(CXX) $^ -o $@

test: all
	@fail=0; \
	for t in $(TEST_BINS); do \
		echo "------------------------------"; \
		./$$t || fail=1; \
	done; \
	if [ $$fail -ne 0 ]; then echo "CÓ TEST THẤT BẠI"; exit 1; \
	else echo "TẤT CẢ CÁC BỘ TEST ĐẠT"; fi

demo: $(BUILD)/pos_app
	@mkdir -p output/demo
	@rm -f output/demo/bills.csv output/demo/kitchen_log.txt output/demo/inventory_state.csv output/demo/session_state.csv
	@./$(BUILD)/pos_app --demo

clean:
	rm -rf $(BUILD)

-include $(wildcard $(BUILD)/*.d $(BUILD)/tests/*.d)
