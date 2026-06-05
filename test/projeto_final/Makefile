PROG = proj

# timer.c compilado directamente (para o --wrap do LCF funcionar)
SRCS = main.c timer.c deque.c vector.c stack.c rtc.c screen_settings.c screen_start.c font.c game_state.c scene.c obstacle.c game_timer.c

CFLAGS += -pedantic
CFLAGS += -I../lab3 -I../lab5 -I.

LAB3_LIB = liblab3.a
LAB3_OBJS = lab3_keyboard.o lab3_utils.o

LAB4_LIB = liblab4.a
LAB4_OBJS = lab4_kbc.o lab4_mouse.o lab4_utils.o

LAB5_LIB = liblab5.a
LAB5_OBJS = lab5_graphics.o lab5_videocard.o lab5_utils.o

DPADD += ${LIBLCF}
LDADD += -L. -llab3 -llab4 -llab5 -llcf -lm

${PROG}: ${LAB3_LIB} ${LAB4_LIB} ${LAB5_LIB}

${LAB3_LIB}: ${LAB3_OBJS}
	ar rcs ${.TARGET} ${.ALLSRC}

${LAB4_LIB}: ${LAB4_OBJS}
	ar rcs ${.TARGET} ${.ALLSRC}

${LAB5_LIB}: ${LAB5_OBJS}
	ar rcs ${.TARGET} ${.ALLSRC}

lab3_keyboard.o:
	${CC} ${CFLAGS} -c ../lab3/keyboard.c -o lab3_keyboard.o
lab3_utils.o:
	${CC} ${CFLAGS} -c ../lab3/utils.c -o lab3_utils.o
lab4_kbc.o:
	${CC} ${CFLAGS} -c ../lab4/kbc.c -o lab4_kbc.o
lab4_mouse.o:
	${CC} ${CFLAGS} -c ../lab4/mouse.c -o lab4_mouse.o
lab4_utils.o:
	${CC} ${CFLAGS} -c ../lab4/utils.c -o lab4_utils.o
lab5_graphics.o:
	${CC} ${CFLAGS} -c ../lab5/graphics.c -o lab5_graphics.o
lab5_videocard.o:
	${CC} ${CFLAGS} -c ../lab5/videoCard.c -o lab5_videocard.o
lab5_utils.o:
	${CC} ${CFLAGS} -c ../lab5/utils.c -o lab5_utils.o

CLEANFILES += ${LAB3_LIB} ${LAB3_OBJS} ${LAB4_LIB} ${LAB4_OBJS} ${LAB5_LIB} ${LAB5_OBJS}

.include <minix.lcom.mk>
