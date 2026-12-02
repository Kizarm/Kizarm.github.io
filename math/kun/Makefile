PR = module.wasm
VPATH = .
CC = clang
CX = clang++
LD = clang
TARGET = --target=wasm32-unknown-unknown

OBJS  = main.o

CFLAGS = -Wall -Oz -flto $(TARGET)
CFLAGS+= -ffunction-sections -fdata-sections
LFLAGS = -Wl --no-entry --import-memory --lto-O3 --gc-sections
LFLAGS+= --print-gc-sections
# vetsi stack znamena zvetsit i WebAssembly.Memory({ initial: n 64K block })
LFLAGS+= -z stack-size=65536
LFLAGS+= --allow-undefined-file=symbols.txt
GFLAGS = $(TARGET) -nostdlib  $(shell echo $(LFLAGS) | sed -e 's/[ ]/,/g')
LDLIBS =

all: $(PR) test
%.o: %.cpp
	$(CX) -std=c++17 -c $(CFLAGS) -fno-exceptions -fno-rtti $< -o $@
%.o: %.c
	$(CC) -c $(CFLAGS) $< -o $@
$(PR): $(OBJS)
	$(LD) $(GFLAGS) $(OBJS) -o $(PR) $(LDLIBS)
test: main.cpp
	$(CX) -Wall -Oz main.cpp -o test
clean:
	rm -f *.o test
