# CXX := clang++ # gnu make CXX is predefined by platform
CXXFLAGS := @compile_flags.txt 
LDLIBS := -ldjinterop -ltag

engine-cli: engine-cli.cpp compile_flags.txt
	$(CXX) $(CXXFLAGS) $< $(LDLIBS) -o $@

.PHONY: clean
clean:
	rm -f engine-cli
