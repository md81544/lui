CMAKE := cmake
CMAKE_FLAGS :=
JOBS := $(shell nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo 4)
MAKEFLAGS += --no-print-directory

.PHONY: all debug release test clean
all: debug

debug test: CONFIG := Debug
release: CONFIG := Release
test: TARGET := --target lui_tests
debug release test:
	$(CMAKE) -S . -B build/$(CONFIG) -DCMAKE_BUILD_TYPE=$(CONFIG) $(CMAKE_FLAGS)
	$(CMAKE) --build build/$(CONFIG) --parallel $(JOBS) $(TARGET)
	$(if $(filter test,$@),ctest --test-dir build/Debug --output-on-failure)

clean:
	@rm -rf build
	@for link in lui compile_commands.json; do if test -L "$$link"; then unlink "$$link"; fi; done
