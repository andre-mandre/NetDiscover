NAME				:= NetDiscover
COMPILER		:= cc
CFLAGS			:= -Wall -Werror -Wextra -Wpedantic -Wno-unused-parameter -Wno-unused-variable -Wno-unused-function -Wno-unused-but-set-variable -g
INCLUDE_DIR := -Iinc/



BASE_FILE					:= main.c
SRC_DIR						:= src/
OBJS_DIR					:= objs/

ENVIRONMENT_FILES	:= $(addprefix environment/, scan.c parser.c)
HELPER_FILES			:= $(addprefix helper/, convert.c)
SELECT_ENGINE_FILES	:= $(addprefix select-engine/, tui.c)
CORE_ENINE_FILES		:= $(addprefix core-engine/, passive/bsp_capture.c)

MELTING_POT			:= $(BASE_FILE) $(ENVIRONMENT_FILES) $(HELPER_FILES) $(SELECT_ENGINE_FILES) $(CORE_ENINE_FILES)

SRCS							:= $(addprefix $(SRC_DIR), $(MELTING_POT))

# All .c to .o -> See compilation Rule $< $@
OBJS					:= $(addprefix $(OBJS_DIR), $(SRCS:%.c=%.o))




all: $(NAME)

$(NAME): $(OBJS)
	$(COMPILER) $(CFLAGS) $(INCLUDE_DIR) $(OBJS) -o $(NAME)

#Rule to compile all .o files
$(OBJS_DIR)%.o: %.c | $(OBJS_DIR)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDE_DIR) -c $< -o $@

$(OBJS_DIR):
	@mkdir -p $(OBJS_DIR)

clean:
	rm -rf objs/

fclean: clean
	rm $(NAME)

.PHONY: all clean flcean
