####################
### MACOS BUILD ####
####################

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
	rm -rf ./bin/*
	rm -f imgui.ini
	rm -f $(RPI_OBJ) $(RPI_OUT)

####################
#### RPI BUILD #####
####################

RPI_OUT = anwesenheit
RPI_CC  = g++

RPI_SRC_C    = $(wildcard ./*.c) ./glad/src/glad.c
RPI_SRC_CPP  = $(wildcard ./*.cpp) $(wildcard ./imgui-1.89.9/*.cpp) \
            $(wildcard ./imgui-1.89.9/backends/imgui_impl_opengl3.cpp ./imgui-1.89.9/backends/imgui_impl_sdl2.cpp)
RPI_OBJ      = $(RPI_SRC_C:.c=.o) $(RPI_SRC_CPP:.cpp=.o)

RPI_CFLAGS   = $(shell sdl2-config --cflags) -I./glad/include -I./imgui-1.89.9 -I./imgui-1.89.9/backends -D__UNIX__
RPI_LDFLAGS  = $(shell sdl2-config --libs) -ldl -lpthread -lcurl

.PHONY: all clean

all: $(RPI_OUT)

%.o: %.c
	$(RPI_CC) $(RPI_CFLAGS) -c $< -o $@

%.o: %.cpp
	$(RPI_CC) $(RPI_CFLAGS) -c $< -o $@

$(RPI_OUT): $(RPI_OBJ)
	$(RPI_CC) -o $(RPI_OUT) $(RPI_OBJ) $(RPI_LDFLAGS)

# clean:
# 	rm -f $(RPI_OBJ) $(RPI_OUT)
