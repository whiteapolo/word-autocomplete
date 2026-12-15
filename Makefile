all:
	cc main.c libzatar/libzatar.a -o exe -lm -O3 -Wall -Wextra
