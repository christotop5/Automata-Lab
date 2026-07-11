CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g -Iinclude
LDFLAGS =

BUILD_DIR = build
SRC_DIR = src

CORE_SRC = $(SRC_DIR)/core/utils.c \
           $(SRC_DIR)/core/automaton.c \
           $(SRC_DIR)/core/regex.c \
           $(SRC_DIR)/core/equation_system.c \
           $(SRC_DIR)/core/ui.c \
           $(SRC_DIR)/core/library.c

ALGO_SRC = $(SRC_DIR)/algorithms/equation_solver.c \
           $(SRC_DIR)/algorithms/nfa_to_dfa.c \
           $(SRC_DIR)/algorithms/automaton_to_regex.c \
           $(SRC_DIR)/algorithms/complete_dfa.c \
           $(SRC_DIR)/algorithms/state_analysis.c \
           $(SRC_DIR)/algorithms/trim_automaton.c \
           $(SRC_DIR)/algorithms/dfa_to_nfa.c \
           $(SRC_DIR)/algorithms/nfa_epsilon_convert.c \
           $(SRC_DIR)/algorithms/epsilon_closure.c \
           $(SRC_DIR)/algorithms/epsilon_nfa_to_dfa.c \
           $(SRC_DIR)/algorithms/dfa_to_epsilon_nfa.c \
           $(SRC_DIR)/algorithms/thompson.c \
           $(SRC_DIR)/algorithms/minimize.c \
           $(SRC_DIR)/algorithms/glushkov.c \
           $(SRC_DIR)/algorithms/canonize.c \
           $(SRC_DIR)/algorithms/closure_ops.c

VIZ_SRC = $(SRC_DIR)/viz/graph.c
MAIN_SRC = $(SRC_DIR)/main.c

SRC = $(CORE_SRC) $(ALGO_SRC) $(VIZ_SRC) $(MAIN_SRC)
OBJ = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRC))

TARGET = automata-lab

.PHONY: all clean run dirs

all: dirs $(TARGET)

dirs:
	@mkdir -p $(BUILD_DIR)/core $(BUILD_DIR)/algorithms $(BUILD_DIR)/viz

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

run: all
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)
