X_CLEAN		= $(obj)/*.asm $(obj)/*.sym

NAME		:= test
SRC			= test.c

X_PREPARE	+= $(objtree)/rootfs/lib/libuser.a

define CUSTOM_TARGET_CMD
echo [OUTPUT] $@; \
$(LD) $(X_LDFLAGS) $(X_OBJS) $(patsubst %, -L%, $(X_LIBDIRS)) $(patsubst %, -l:lib%.a, $(X_LIBS)) -o $@; \
$(STRIP) $@; \
$(OD) -S $@ > $@.asm; \
$(OD) -t $@ | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > $@.sym; \
cp $@ $(objtree)/rootfs/bin
endef