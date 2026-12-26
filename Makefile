# Tests that run on a computer: make test
CXXFLAGS = -std=c++17 -O1 -g -Wall -Wextra -Wno-misleading-indentation -Wno-format-truncation -fsanitize=address,undefined -Ilib/snifr_core/src
CORE = $(wildcard lib/snifr_core/src/*.cpp)
DEPS = $(CORE) $(wildcard lib/snifr_core/src/*.h) $(wildcard test_host/*)
TESTS = logic app places
test: $(TESTS:%=build/test_%) build/render_design build/show_nearest
	@python3 tools/make_tables.py --check
	@for t in $(TESTS); do ./build/test_$$t || exit 1; done
	@python3 test_host/test_camera_list.py
	@mkdir -p build/out && ./build/render_design build/out && python3 tools/compare.py build/out
build/%: test_host/%.cpp $(DEPS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< $(CORE) -o $@
.PHONY: test
