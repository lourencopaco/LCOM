# name of the program (Minix service)
PROG=lab3

# source code files to be compiled
SRCS = lab3.c

# additional compilation flags
# "-Wall -Wextra -Werror -I . -std=c11 -Wno-unused-parameter" are already set


CFLAGS += -pedantic
CFLAGS += -DLAB3
CFLAGS += -I../lab2

# list of library dependencies (for Lab 2, only LCF library)
DPADD += ${LIBLCF} ${LIB_NAME}
LDADD += -llcf
LDADD += -L../lab2
LDADD += -ltimer
LDADD += -L. -lkeyboard

LIB_NAME = libkeyboard.a
LIB_SRCS = keyboard.c utils.c 
LIB_OBJS = ${LIB_SRCS:.c=.o}
CLEANFILES += ${LIB_NAME} ${LIB_OBJS} 

all: lib
lib: ${LIB_OBJS}
	ar rcs ${LIB_NAME} ${LIB_OBJS}

# include LCOM's makefile that does all the "heavy lifting"
.include <minix.lcom.mk>