ifneq ($(host),$(build))
host_toolchain:=$(host)-
endif

default_host_CC = $(host_toolchain)gcc
default_host_CXX = $(host_toolchain)g++
default_host_AR = $(host_toolchain)ar
default_host_RANLIB = $(host_toolchain)ranlib
default_host_STRIP = $(host_toolchain)strip
default_host_NM = $(host_toolchain)nm
default_host_OBJCOPY = $(host_toolchain)objcopy
default_host_OBJDUMP = $(host_toolchain)objdump

define add_host_tool_func
ifneq ($(filter $(origin $1),undefined default),)
# Do not consider the well-known var $1 if it is undefined or is taking a value
# that is predefined by "make" (e.g. the make variable "CC" has a predefined
# value of "cc")
$(host_os)_$1?=$$(default_host_$1)
$(host_arch)_$(host_os)_$1?=$$($(host_os)_$1)
$(host_arch)_$(host_os)_$(release_type)_$1?=$$($(host_os)_$1)
else
$(host_os)_$1=$(or $($1),$($(host_os)_$1),$(default_host_$1))
$(host_arch)_$(host_os)_$1=$(or $($1),$($(host_arch)_$(host_os)_$1),$$($(host_os)_$1))
$(host_arch)_$(host_os)_$(release_type)_$1=$(or $($1),$($(host_arch)_$(host_os)_$(release_type)_$1),$$($(host_os)_$1))
endif
host_$1=$$($(host_arch)_$(host_os)_$1)
endef

define add_host_flags_func
ifeq ($(filter $(origin $1),undefined default),)
$(host_arch)_$(host_os)_$1 = $($1)
$(host_arch)_$(host_os)_$(release_type)_$1 =
else
$(host_arch)_$(host_os)_$1 += $($(host_os)_$1)
$(host_arch)_$(host_os)_$(release_type)_$1 += $($(host_os)_$(release_type)_$1)
endif
host_$1 = $$($(host_arch)_$(host_os)_$1)
host_$(release_type)_$1 = $$($(host_arch)_$(host_os)_$(release_type)_$1)
endef

$(foreach tool,CC CXX AR RANLIB STRIP NM OBJCOPY OBJDUMP DSYMUTIL,$(eval $(call add_host_tool_func,$(tool))))
$(foreach flags,CFLAGS CXXFLAGS CPPFLAGS LDFLAGS, $(eval $(call add_host_flags_func,$(flags))))

# GCC bug workaround (https://gcc.gnu.org/bugzilla/show_bug.cgi?id=111843)
ifneq (,$(findstring gcc,$(host_CC))$(findstring g++,$(host_CXX)))
$(host_arch)_$(host_os)_CFLAGS += -fstack-reuse=none
$(host_arch)_$(host_os)_CXXFLAGS += -fstack-reuse=none
endif

ifeq ($(NO_HARDEN),)
$(host_arch)_$(host_os)_CFLAGS += -fstack-protector-all
$(host_arch)_$(host_os)_CXXFLAGS += -fstack-protector-all
ifneq (,$(findstring gcc,$(host_CC))$(findstring clang,$(host_CC)))
$(host_arch)_$(host_os)_CFLAGS += -fcf-protection=full
$(host_arch)_$(host_os)_CXXFLAGS += -fcf-protection=full
endif
ifneq ($(host_os),mingw32)
$(host_arch)_$(host_os)_CFLAGS += -fstack-clash-protection
$(host_arch)_$(host_os)_CXXFLAGS += -fstack-clash-protection
endif
ifeq ($(host_arch),aarch64)
$(host_arch)_$(host_os)_CFLAGS += -mbranch-protection=standard
$(host_arch)_$(host_os)_CXXFLAGS += -mbranch-protection=standard
endif
ifeq ($(host_arch),arm64)
ifeq ($(host_os),darwin)
$(host_arch)_$(host_os)_CFLAGS += -mbranch-protection=bti
$(host_arch)_$(host_os)_CXXFLAGS += -mbranch-protection=bti
else
$(host_arch)_$(host_os)_CFLAGS += -mbranch-protection=standard
$(host_arch)_$(host_os)_CXXFLAGS += -mbranch-protection=standard
endif
endif
$(host_arch)_$(host_os)_LDFLAGS += -Wl,-z,relro -Wl,-z,now -Wl,-z,separate-code
endif
