CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
JSON_URL = https://raw.githubusercontent.com/nlohmann/json/v3.11.3/single_include/nlohmann/json.hpp
JSON_SHA256 = 9bea4c8066ef4a1c206b2be5a36302f8926f7fdc6087af5d20b417d0cf103ea6

keytrail: main.cpp vendor/json.hpp
	$(CXX) $(CXXFLAGS) -I. -o keytrail main.cpp

vendor/json.hpp:
	mkdir -p vendor
	curl -sL -o $@ $(JSON_URL)
	echo "$(JSON_SHA256)  $@" | sha256sum -c -

test: keytrail
	sh tests/run.sh
clean:
	rm -f keytrail
.PHONY: test clean
