CFLAGS=-Wall -Wextra -O3 -g -std=c99 -pedantic
TARGET=riscv

.PHONY: all test run default clean

all default: ${TARGET}

test run: ${TARGET}
	./${TARGET}

${TARGET}: ${TARGET}.c ${TARGET}.h makefile
	${CC} ${CFLAGS} -o $@ $<

clean:
	git clean -dffx
