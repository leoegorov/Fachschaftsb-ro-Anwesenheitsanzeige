OUT = anwesenheit
CC  = g++

SRC_C    = $(wildcard ./*.c) ./glad/src/glad.c
SRC_CPP  = $(wildcard ./*.cpp) $(wildcard ./imgui-1.89.9/*.cpp) \
            $(wildcard ./imgui-1.89.9/backends/imgui_impl_opengl3.cpp ./imgui-1.89.9/backends/imgui_impl_sdl2.cpp)
OBJ      = $(SRC_C:.c=.o) $(SRC_CPP:.cpp=.o)

CFLAGS   = $(shell sdl2-config --cflags) -I./glad/include -I./imgui-1.89.9 -I./imgui-1.89.9/backends -D__UNIX__
LDFLAGS  = $(shell sdl2-config --libs) -ldl -lpthread -lcurl

.PHONY: all clean

all: $(OUT)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT): $(OBJ)
	$(CC) -o $(OUT) $(OBJ) $(LDFLAGS)

clean:
	rm -f $(OBJ) $(OUT)
