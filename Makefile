CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -I include

.PHONY: test firmware upload

test:
	$(CXX) $(CXXFLAGS) host/ring_math_test.cpp -o /tmp/wake-ring-test
	/tmp/wake-ring-test
	node host/engine.test.cjs

ENV ?= nodemcuv2

firmware:
	pio run -e $(ENV)

upload:
	pio run -e $(ENV) -t upload
	pio run -e $(ENV) -t uploadfs
