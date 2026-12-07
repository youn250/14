ifeq ($(OS),Windows_NT)
TARGET = SMMarble.exe
else
TARGET = SMMarble
endif
SRCS = main.c smm_object.c smm_database.c
OBJS = $(SRCS:.c=.o)
CC = gcc
CFLAGS = -g -Wall

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

main.o: smm_common.h smm_object.h smm_database.h
smm_object.o: smm_common.h smm_object.h
smm_database.o: smm_common.h smm_database.h

clean:
ifeq ($(OS),Windows_NT)
	cmd /C "del /Q *.o SMMarble.exe 2>NUL & exit /B 0"
else
	rm -f $(OBJS) $(TARGET)
endif
