# Unit test af hændelsesdetekteringen med mock-ringbuffer og syntetiske klap.
# Kræver ingen hardware og kan køres på en almindelig computer.
#
# Køres fra denne mappe (code/node/tests/event_detection):
#   make              bygger test_event_detection
#   make run          bygger og kører testen
#   make clean        sletter programmet
#
# På macOS: mangler Apple clang std::jthread, så brug GCC fra Homebrew:
#   make run CXX=g++-14

CXX      ?= g++
CXXFLAGS ?= -std=c++23 -O2 -Wall -Wextra -pthread

# Stier i forhold til denne mappe
NODE_DIR := ../..
CODE_DIR := $(NODE_DIR)/..
ED_DIR   := $(NODE_DIR)/system/event_detection
COMMON   := $(CODE_DIR)/common
EXTERNAL := $(CODE_DIR)/tools/external

INCLUDES := -Imocks -I$(ED_DIR) -I$(COMMON) -I$(EXTERNAL)/json_dto -I$(EXTERNAL)/rapidjson

SRCS := test_event_detection.cpp \
        $(ED_DIR)/event_detection.cpp \
        $(ED_DIR)/sliding_rms.cpp

HEADERS := $(wildcard $(ED_DIR)/*.h) $(wildcard mocks/*.h) $(wildcard $(COMMON)/*.h)

TARGET := test_event_detection

.PHONY: all run clean

all: $(TARGET)

# Genbygges hvis en af kilde- eller headerfilerne er ændret
$(TARGET): $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SRCS) -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
