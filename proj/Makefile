PROG=proj

SRCS = main.c \
       square.c \
       graphic.c \
       animation.c \
       keyboard.c \
       timer.c \
       utils.c \
       videoCard.c \
       player.c

CPPFLAGS += -pedantic -D_LCOM_OPTIMIZED_

DPADD += ${LIBLCF}
LDADD += -llcf

.include <minix.lcom.mk>