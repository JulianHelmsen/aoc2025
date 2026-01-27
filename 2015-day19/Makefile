MYLIBC_DIR = ../myclib
CFLAGS = -Wall -Werror -Wextra -pedantic -I$(MYLIBC_DIR)/include -Wshadow -O3
LDFLAGS = -L$(MYLIBC_DIR) -lmylibc -lm

all: main.c mylibc
	$(CC) -o main -g main.c -I../common $(CFLAGS) $(LDFLAGS)

mylibc:
	$(MAKE) -C $(MYLIBC_DIR) all

