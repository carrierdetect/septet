# SeptetConfigure.cmake - answer the platform questions that h/config.h asks
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# This is tier 1's half of the contract described in plan.md: it reaches, by
# probing, the same answers that config/<platform>.h states by hand. Every
# variable set here must appear in h/config.h.in, and nothing here may set a
# variable that is not declared there -- util/check-macros.py enforces the
# other direction, from the sources inwards.
#
# Three kinds of answer live below, and the distinction matters more than it
# looks:
#
#   probed    a compile or link test settles it (does strdup exist?)
#   derived   the platform personality settles it (is this BSD or System V?)
#   chosen    the builder settles it (do we want X.25 support?)
#
# A macro in the second or third class is NOT probed, and says why. The
# temptation is to probe everything; resisting it is what keeps the generated
# header comparable to the hand-written ones.

include(CheckSymbolExists)
include(CheckIncludeFile)

# The probes must run under the same dialect as the build, or they answer a
# different question than the one the compiler will ask. glibc gates swathes
# of its interface on the feature-test macros that -std=gnu17 implies and
# -std=c17 does not; probing without this reports strdup absent on a system
# that plainly has it.
set(CMAKE_REQUIRED_FLAGS "-std=gnu17")

# ---------------------------------------------------------------------------
# 1. Operating system personality  [derived]
# ---------------------------------------------------------------------------
#
# Exactly one of BSD42, SYS5 or ROS, with suboptions. This cannot be probed:
# it is not a question about a symbol but about which of two 1980s lineages
# the system's interfaces descend from, and both lineages have since
# converged on POSIX. The config/ headers assert it, so tier 1 asserts it too.

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
	set(BSD42 1)		# glibc presents the Berkeley interfaces
	set(BSD43 1)
	set(LINUX 1)
elseif(CMAKE_SYSTEM_NAME MATCHES "^(FreeBSD|NetBSD|OpenBSD|DragonFly)$")
	set(BSD42 1)
	set(BSD43 1)
	set(BSD44 1)		# these are 4.4BSD's actual descendants
elseif(CMAKE_SYSTEM_NAME STREQUAL "SunOS")
	set(SYS5 1)
	set(SVR4 1)
elseif(CMAKE_SYSTEM_NAME STREQUAL "CYGWIN")
	set(BSD42 1)
	set(CYGWIN 1)
else()
	message(FATAL_ERROR
		"Septet: no tier 1 personality for CMAKE_SYSTEM_NAME="
		"'${CMAKE_SYSTEM_NAME}'.\n"
		"Add one to cmake/SeptetConfigure.cmake, or build this "
		"platform the tier 2 way: copy config/<platform>.h over "
		"h/config.h and use the legacy makefiles.")
endif()

# ---------------------------------------------------------------------------
# 1a. C library features  [probed, except where noted]
#
# Each says "the platform already provides this, do not compile ISODE's".
# ---------------------------------------------------------------------------

check_symbol_exists(writev "sys/uio.h" HAVE_WRITEV)
check_symbol_exists(vsprintf "stdio.h" HAVE_VSPRINTF)
check_symbol_exists(tempnam "stdio.h" HAVE_TEMPNAM)
check_symbol_exists(getcwd "unistd.h" HAVE_GETCWD)
check_symbol_exists(strdup "string.h" HAVE_STRDUP)
check_symbol_exists(asprintf "stdio.h" HAVE_ASPRINTF)
check_symbol_exists(getdirentries "dirent.h" HAVE_GETDIRENTRIES)
check_symbol_exists(sigaction "signal.h" HAVE_SIGACTION)

if(HAVE_WRITEV)
	set(WRITEV 1)
endif()
if(HAVE_VSPRINTF)
	set(VSPRINTF 1)
endif()
if(HAVE_TEMPNAM)
	set(TEMPNAM 1)
endif()
if(HAVE_GETCWD)
	set(GETCWD 1)
endif()
if(HAVE_STRDUP)
	set(STRDUP 1)
endif()
if(HAVE_ASPRINTF)
	# Not the same function as ISODE's. See the note in h/config.h.in:
	# defining this suppresses compat/asprintf.c so the names stop
	# colliding, it does not make the two interchangeable.
	set(ASPRINTF 1)
endif()
if(HAVE_GETDIRENTRIES)
	set(NFS 1)		# the macro is named for where the call came from
endif()

# GETDENTS is misleadingly named, and probing the name it carries gives the
# wrong answer. It does not ask whether getdents(2) exists -- glibc has never
# exported that symbol, only getdents64 and only since 2.30. What it gates, in
# h/usr.dirent.h, is whether to use the system <dirent.h> or to compile
# ISODE's own 1986 replacement directory library in dirent/. So the question
# to ask is whether <dirent.h> supplies the POSIX interface, which is what
# every tier 1 platform actually has.
check_symbol_exists(readdir "dirent.h" HAVE_POSIX_READDIR)
if(HAVE_POSIX_READDIR)
	set(GETDENTS 1)
endif()

# BSDSIGS  [derived]
#
# This is a question about behaviour, not about a symbol: does a handler stay
# installed after the signal is delivered, or does the system reset it to
# SIG_DFL in the System V way? compat/signals.c reimplements reliable signals
# on top of the resetting kind when this is unset, and acsap/aetdase.c and 16
# other files reinstall their handler by hand. No compile test distinguishes
# the two, and a run test would not survive cross-compilation, so it is
# derived: every system with POSIX sigaction has the reliable semantics.
if(HAVE_SIGACTION)
	set(BSDSIGS 1)
endif()

# ---------------------------------------------------------------------------
# 1b. C library gaps  [probed]
#
# Opposite polarity: each says the platform does NOT have the function, so
# compile Septet's replacement from compat/. Silence means it is present,
# which is why the 34 config headers written before this convention need no
# change.
# ---------------------------------------------------------------------------

check_symbol_exists(ecvt "stdlib.h" HAVE_ECVT)
check_symbol_exists(insque "search.h" HAVE_INSQUE)
check_symbol_exists(sigblock "signal.h" HAVE_SIGBLOCK)
check_symbol_exists(syslog "syslog.h" HAVE_SYSLOG)

if(NOT HAVE_ECVT)
	set(MISSING_ECVT 1)
endif()
if(NOT HAVE_INSQUE)
	set(MISSING_INSQUE 1)
endif()
if(NOT HAVE_SIGBLOCK)
	set(MISSING_SIGMASK 1)
endif()
if(NOT HAVE_SYSLOG)
	set(MISSING_SYSLOG 1)
endif()

# ---------------------------------------------------------------------------
# 2. Network and transport  [chosen]
#
# Which transports to compile is a build option, not a property of the host.
# X25 and TP4 want vendor stacks that no tier 1 platform ships, so they
# default off and are offered rather than probed.
# ---------------------------------------------------------------------------

if(SEPTET_WITH_TCP)
	set(TCP 1)
	set(SOCKETS 1)		# the only TCP flavour tier 1 has; EXOS and
				# WINTLI are tier 3 hardware
endif()
if(SEPTET_WITH_X25)
	set(X25 1)
endif()
# TP4 needs a provider as well as the switch. TP4 on its own compiles the
# transport-independent half -- tsaplisten.c declares tp4listen and puts it in
# the provider table -- and none of its three definitions, each of which is
# behind the macro for one interface. Before this existed, SEPTET_WITH_TP4=ON
# set TP4 alone and the link failed on tp4listen, tp4accept1, tp4accept2 and
# tp4unique. So the switch picks an interface, and bsd is the default because
# it is the one with a free stack under it.
if(SEPTET_WITH_TP4)
	set(TP4 1)
	if(SEPTET_TP4_PROVIDER STREQUAL "bsd")
		set(BSD_TP4 1)
		# h/tp4.h includes <netiso/iso.h>, <netiso/iso_errno.h> and
		# <netiso/tp_user.h>, which is the 4.4BSD interface: whoever
		# ships those headers owns the contract. No tier 1 platform
		# has them in 2027 -- NetBSD removed sys/netiso, and Linux
		# never had it -- so they come from the stack being built
		# against. Fail at configure time with the reason rather than
		# in the middle of a compile. See doc/clns.md.
		#
		# A supplier may announce itself through pkg-config --
		# netiso ships netiso.pc -- so ask, but only as a
		# convenience. The check below stays the floor, because it
		# is the one that is true everywhere: NetBSD with sys/netiso
		# restored satisfies the contract with no package at all, and
		# Plan 9, Solaris 1 and Solaris 2 have no pkg-config for it to
		# answer. Septet depends on the 4.4BSD interface, not on any
		# one implementation of it, so nothing here may require a
		# particular supplier.
		#
		# Only the include directories are taken. The libraries come
		# in at step 5 of doc/clns.md, when there is a libtp4 to link
		# rather than headers to include; taking them now would link
		# libclnp into every program for nothing.
		find_package(PkgConfig QUIET)
		if(PkgConfig_FOUND)
			pkg_check_modules(NETISO QUIET netiso)
		endif()
		if(NETISO_FOUND)
			message(STATUS
				"netiso ${NETISO_VERSION} via pkg-config: "
				"${NETISO_INCLUDE_DIRS}")
			set(SEPTET_NETISO_INCLUDE_DIRS
				"${NETISO_INCLUDE_DIRS}")
			list(APPEND CMAKE_REQUIRED_INCLUDES
				${NETISO_INCLUDE_DIRS})
		endif()
		check_include_file("netiso/iso.h" HAVE_NETISO_ISO_H)
		if(NOT HAVE_NETISO_ISO_H)
			message(FATAL_ERROR
				"SEPTET_TP4_PROVIDER=bsd needs the 4.4BSD "
				"netiso headers (netiso/iso.h and friends). "
				"Install a supplier -- netiso's \"make "
				"install PREFIX=...\" ships netiso.pc -- and "
				"either put its pkgconfig directory on "
				"PKG_CONFIG_PATH, or point "
				"CMAKE_REQUIRED_INCLUDES or CMAKE_C_FLAGS at "
				"it by hand; see doc/clns.md.")
		endif()
	elseif(SEPTET_TP4_PROVIDER STREQUAL "sunlink")
		set(SUN_TP4 1)
	elseif(SEPTET_TP4_PROVIDER STREQUAL "tli")
		set(TLI_TP 1)
	elseif(SEPTET_TP4_PROVIDER STREQUAL "xti")
		set(XTI_TP 1)
	else()
		message(FATAL_ERROR
			"SEPTET_TP4_PROVIDER must be bsd, sunlink, tli or xti, "
			"not \"${SEPTET_TP4_PROVIDER}\"")
	endif()
endif()
if(SEPTET_WITH_BIND)
	set(BIND 1)
endif()
if(SEPTET_NOGOSIP)
	set(NOGOSIP 1)
endif()

# ---------------------------------------------------------------------------
# 3-5. The rest  [chosen]
# ---------------------------------------------------------------------------

if(SEPTET_DEBUG)
	set(DEBUG 1)
endif()
if(SEPTET_WITH_PP)
	set(USE_PP 1)
endif()

# Valued macros. Sources carry their own defaults behind #ifndef, so these
# stay unset unless asked for. cmakedefine keys off the macro's own name, and
# the template spells the value as an @-substitution beside it, so one
# variable does both jobs: set it and the line becomes a definition carrying
# its contents; leave it unset and the line becomes an undef comment.
if(SEPTET_ANON)
	set(ANON "${SEPTET_ANON}")
endif()
if(SEPTET_TSDU_COPY_LIMIT)
	set(TSDU_COPY_LIMIT "${SEPTET_TSDU_COPY_LIMIT}")
endif()

# ---------------------------------------------------------------------------
# Generate the contract
# ---------------------------------------------------------------------------
#
# Into the build tree, not into h/. The legacy build copies
# config/<platform>.h to h/config.h, and a quoted #include from inside h/
# searches that directory before any -I, so a file left there by an earlier
# ./make would silently win over this one and the cmake build would compile
# against someone else's answers. Keeping the generated copy out of the source
# tree means the two builds cannot shadow each other, and lets two cmake build
# directories hold different options at once.

if(EXISTS "${PROJECT_SOURCE_DIR}/h/config.h")
	message(FATAL_ERROR
		"Septet: h/config.h exists in the source tree.\n"
		"A quoted include from inside h/ finds that file before the "
		"generated one, so the build would use it instead. It is "
		"left behind by the legacy makefile build; remove it with "
		"'rm h/config.h' and configure again.")
endif()

file(MAKE_DIRECTORY "${PROJECT_BINARY_DIR}/h")
configure_file("${PROJECT_SOURCE_DIR}/h/config.h.in"
	       "${PROJECT_BINARY_DIR}/h/config.h"
	       @ONLY)
