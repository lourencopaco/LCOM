# name of the program (Minix service)
PROG=lab2 

# source code files to be compiled
SRCS = lab2.c #timer.c utils.c

# additional compilation flags
# "-Wall -Wextra -Werror -I . -std=c11 -Wno-unused-parameter" are already set
CFLAGS += -pedantic

# list of library dependencies (for Lab 2, only LCF library)
DPADD += ${LIBLCF} ${LIB_NAME}
LDADD += -llcf -L.
LDADD += -ltimer

LIB_NAME = libtimer.a
LIB_SRCS = timer.c utils.c 
LIB_OBJS = ${LIB_SRCS:.c=.o}
CLEANFILES += ${LIB_NAME} ${LIB_OBJS}

all: lib

lib: ${LIB_OBJS}
	ar rcs ${LIB_NAME} ${LIB_OBJS}
# include LCOM's makefile that does all the "heavy lifting"
.include <minix.lcom.mk>
