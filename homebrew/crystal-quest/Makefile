TARGET = EBOOT
OBJS = main.o
INCDIR =
CFLAGS = -O2 -G0 -Wall -Wextra
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)
LIBS = -lpspgum -lpspgu -lpspctrl -lpspdisplay -lpspge -lpspkernel -lm
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Crystal Quest
PSP_EBOOT_ICON =
PSP_EBOOT_PIC0 =
PSP_EBOOT_PIC1 =
PSP_EBOOT_SND0 =
PSP_EBOOT_PSAR =

PSPSDK := $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
