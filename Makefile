PRJ=$(OO_SDK_HOME)
SETTINGS=$(PRJ)/settings

all : ponctuateur

include $(SETTINGS)/settings.mk
include $(SETTINGS)/std.mk
include $(SETTINGS)/stdtarget.mk

PONCTUATEUR_CFLAGS=$(CC_FLAGS) -std=c++20 $(CC_INCLUDES) $(CC_DEFINES) \
	-Wall -g -O0

.PHONY : clean all

%.o : %.cxx
	$(CC) $(PONCTUATEUR_CFLAGS) -o $@ $<

ponctuateur.o : ponctuateur.hxx

main.o : ponctuateur.hxx

ponctuateur : main.o ponctuateur.o
	$(LINK) $(EXE_LINK_FLAGS) $(LINK_LIBS) -o $@ $^ \
	$(CPPUHELPERLIB) $(CPPULIB) $(SALHELPERLIB) $(SALLIB) $(STDC++LIB)

clean :
	rm -f *.o ponctuateur
