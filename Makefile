MAKEFLAGS += --no-builtin-rules
PLUGIN := analyzer/build/IntervalPass.so
SUITE ?= all
TIMEOUT ?= 30
JOBS ?= 4

.PHONY: all build bench eval demo clean

all: bench
	$(MAKE) --no-print-directory eval

build:
	mkdir -p analyzer/build
	cd analyzer/build && cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -Wno-dev > /dev/null && $(MAKE) --no-print-directory

bench: build
	python3 scripts/run_pipeline.py --suite $(SUITE) --timeout $(TIMEOUT) --jobs $(JOBS)

eval:
	python3 scripts/metrics.py --suite $(SUITE)

BENCH ?= benchmarks/oob/02_loops.c
PASS_OPTS ?= dump
demo: build
	@mkdir -p build
	clang -emit-llvm -S -g -O0 -Xclang -disable-O0-optnone -fno-discard-value-names -w $(BENCH) -o build/demo.ll
	opt -load-pass-plugin=$(PLUGIN) -passes="interval<$(PASS_OPTS)>" -disable-output build/demo.ll

clean:
	rm -rf analyzer/build build results/raw
