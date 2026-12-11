# Các lệnh này dùng với GNU Make trong Linux, WSL2 hoặc macOS.
.PHONY: build demo test run clean

CMAKE ?= cmake

build:
	$(CMAKE) -S . -B build
	$(CMAKE) --build build

demo: build
	./build/pos_app --demo

test: build
	./build/pos_test

run: build
	./build/pos_app

clean:
	$(CMAKE) -E remove_directory build
