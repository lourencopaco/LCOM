PROG = lab5
SRCS = lab5.c graphic.c utils.c timer.c keyboard.c animation.c videoCard.c
CFLAGS += -pedantic
DPADD += ${LIBLCF}
LDADD += -llcf
.include <minix.lcom.mk>

lib:
	ar rcs liblab5.a lab5.o graphic.o utils.o timer.o keyboard.o animation.o videoCard.o

animation_test: animation.c graphic.c videoCard.c utils.c timer.c keyboard.c
	cc -DANIMATION_STANDALONE -o animation_test \
		animation.c graphic.c videoCard.c utils.c timer.c keyboard.c \
		-llcf
