
TARGET = GUNZ_PSP

OBJS = src/main.o

CFLAGS = -O2 -G0 -Wall
CXXFLAGS = $(CFLAGS)

LIBS = -lpspgum -lpspgu -lpspge -lpspdisplay -lpspctrl -lpspkernel

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = GUNZ PSP

BUILD_PRX = 1

include $(PSPSDK)/lib/build.mak
