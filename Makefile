OBJDIR = .
SRCDIR = .
INCLUDES = -I $(shell pwd)
OUTDIR = .

## General Flags
PROGRAM = minifec


# This is pretty much the config
SUBDIRS = 
.PHONY : $(SUBDIRS) clean

INCLUDES += $(foreach sd,$(SUBDIRS),-I ../$(sd))
BUILD_LIBS += $(foreach sd,$(SUBDIRS), $(sd)/$(sd).a)

$(info $(INCLUDES))

export PLATFORM_CC = gcc
export PLATFORM_LD = gcc
export PLATFORM_AR = ar
export PLATFORM_CFLAGS = -Wall -Wextra -O0 $(INCLUDES)
export PLATFORM_LDFLAGS = -lpulse-simple

## Objects that must be built in order to link
OBJECTS =                                               \
                        $(OBJDIR)/main.o                \
                        $(OBJDIR)/codec.o               \


## Build both compiler and program
all: $(PROGRAM)

$(SUBDIRS):
	if test ! -f $@/Makefile; then rm -rf $@ ; ln -s ../../$@ $@ ; fi
	$(MAKE) -C $@

$(PROGRAM): $(SUBDIRS) $(OBJECTS)
	$(PLATFORM_LD) $(OBJECTS) $(BUILD_LIBS) $(PLATFORM_LDFLAGS) -o $(OBJDIR)/$(PROGRAM)


## Compile source files
$(OBJDIR)/%.o : $(SRCDIR)/%.c
	$(PLATFORM_CC) $(PLATFORM_CFLAGS) -c -o $(OBJDIR)/$*.o $< 

clean:
	rm -rf $(OBJECTS)
	rm -rf $(PROGRAM)
	for dir in $(SUBDIRS); do $(MAKE) clean -C $$dir; done
	rm -rf $(SUBDIRS)

