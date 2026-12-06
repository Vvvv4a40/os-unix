CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic

.PHONY: all clean
all: dedup

dedup: main.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $(LDFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f dedup
