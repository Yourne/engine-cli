# CXX := clang++ # gnu make CXX is predefined by platform
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic
LDLIBS := -ldjinterop -ltag

engine-cli: engine-cli.cpp
	$(CXX) $(CXXFLAGS) $< $(LDLIBS) -o $@

.PHONY: clangd clean
clangd:
	@test -n "$$NIX_CFLAGS_COMPILE" || { echo "Run make clangd inside nix-shell"; exit 1; }
	@# Ask the wrapped compiler for all include paths, including libc++.
	@printf '%s\n' $(CXXFLAGS) > compile_flags.txt.tmp
	@$(CXX) $(CXXFLAGS) -E -x c++ -v /dev/null 2>&1 | \
	  awk '/^#include <.*> search starts here:/ { paths=1; next } \
	       /^End of search list/ { done=1; exit } \
	       paths && !/framework directory/ { sub(/^ +/, ""); print "-isystem"; print } \
	       END { if (!done) exit 1 }' >> compile_flags.txt.tmp
	@mv compile_flags.txt.tmp compile_flags.txt

clean:
	rm -f engine-cli
