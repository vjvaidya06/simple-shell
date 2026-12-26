CC = g++
CFLAGS = -std=c++23 -Wall -Wextra -g -MMD -MP

# all: mysh

# mysh: main.cpp builtins.cpp builtins.hpp myshPOSIX.cpp myshPOSIX.hpp tokenizer.cpp tokenizer.hpp wildcardExpansion.cpp wildcardExpansion.hpp PosixFD.cpp PosixFD.hpp
	# $(CC) $(CFLAGS) -o mysh main.cpp builtins.cpp myshPOSIX.cpp tokenizer.cpp wildcardExpansion.cpp PosixFD.cpp

# clean:
	# rm -f mysh

SRCS = $(filter-out myshWindows.cpp, $(wildcard *.cpp))
OBJS = $(SRCS:.cpp=.o)
DEPS = $(OBJS:.o=.d)
TARGET = mysh

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS)

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)

