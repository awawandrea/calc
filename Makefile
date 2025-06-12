SRCS := $(shell find src/ -name '*.c')
OBJS := $(SRCS:.c=.o)
DEPS := $(SRCS:.c=.d)

ifeq ($(DEBUG),1)
	CFLAGS := -g -fsanitize=address,undefined
else
	CFLAGS := -O2 -DNDEBUG
endif

all: calc

%.d: %.c
	gcc -MT $(@:.d=.o) -MF $@ -MM $<

src/%.o: src/%.c src/%.d
	gcc -c -o $@ -Wall -Wextra $(CFLAGS) -std=c99 $<

calc: $(OBJS)
	gcc -o $@ -Wall -Wextra $(CFLAGS) -std=c99 $^ -lm -lreadline

.PHONY: clean
clean:
	-rm src/*.d
	-rm src/*.o

-include $(DEPS)
