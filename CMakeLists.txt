# CMakeLists.txt - tier 1 build for Septet
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# This builds Septet on modern Linux and BSD. It is one of two build systems
# and deliberately not the only one: the vintage platforms in tiers 2 and 3
# keep ISODE's own makefiles, because Plan 9 has no POSIX shell by default and
# Solaris 1 has no cmake. The two meet at h/config.h and at the object lists,
# and nowhere else. plan.md has the reasoning; doc/porting.md has the rules.
#
# Build it the usual way, out of tree:
#
#	cmake -B build && cmake --build build

# 3.18 for "cmake -E cat", which support/ uses to build the isoentities and
# isomacros tables the way ISODE's makefile does. Debian 11 shipped 3.18, so
# the floor costs nothing anyone is likely to notice.
cmake_minimum_required(VERSION 3.18)

# No VERSION here on purpose. It used to say 8.0.0, which is ISODE's number
# for a release made on 19 June 1992 and not Septet's. The comment that used
# to stand here was right about the rest, and a later edit of mine wrongly
# "corrected" it: 18 modules do each carry checked-in version.major and
# version.minor files saying 8.0, six of those are stamped into the binaries
# by util/version.sh, and those stamps are reported -- the DSA goes as far as
# publishing its one in the Directory. doc/versioning.md has the inventory.
#
# Septet's own release string lives in the VERSION file instead, read below,
# because cmake is not the only build here: tiers 2 and 3 have no configure
# step, so a number only cmake can see is a number a Plan 9 build cannot
# report. compat/Makefile reads the same file with a backquoted cat, which
# needs nothing of make itself. See doc/versioning.md, where the scheme is
# still proposed.
project(Septet
	DESCRIPTION "ISO/OSI networking, forked from ISODE 8.0"
	HOMEPAGE_URL "https://github.com/carrierdetect/septet"
	LANGUAGES C)

# One line, no trailing newline trouble: file(STRINGS) drops it. The legacy
# makefiles read the same file with cat, so there is one source of truth and
# the tiers cannot drift.
file(STRINGS "${PROJECT_SOURCE_DIR}/VERSION" SEPTET_VERSION LIMIT_COUNT 1)
if(NOT SEPTET_VERSION)
	message(FATAL_ERROR "VERSION is empty or missing")
endif()

# And the lineage, which is fixed and is not Septet's release: this is ISODE
# 8.0, whatever Septet's own number turns out to be, and that is the answer an
# interop report wants.
set(SEPTET_ISODE_VERSION "8.0")

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

if(PROJECT_SOURCE_DIR STREQUAL PROJECT_BINARY_DIR)
	message(FATAL_ERROR
		"Septet: build out of tree. The legacy makefiles build in "
		"place and the two would overwrite each other's objects. "
		"Use 'cmake -B build'.")
endif()

# ---------------------------------------------------------------------------
# Build type
# ---------------------------------------------------------------------------
#
# Debug when nothing is asked for, which is -g and no optimisation: exactly
# what config/<platform>.make has always compiled with. Turning optimisation
# on is a real decision, not a default -- this is 1980s C, written when
# compilers did not assume strict aliasing or that signed overflow cannot
# happen, and -O2 is where such code starts behaving differently. It wants a
# test suite behind it before it becomes the default, which is phase 6.

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE Debug CACHE STRING
		"Build type; Debug matches what ISODE's own makefiles use" FORCE)
	set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
		Debug Release RelWithDebInfo MinSizeRel)
endif()

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------

option(SEPTET_WITH_TCP   "RFC 1006 transport over TCP/IP"          ON)
option(SEPTET_WITH_X25   "X.25 transport (needs a vendor stack)"   OFF)
option(SEPTET_WITH_TP4   "Real TP4 (needs a stack under it)"       OFF)
set(SEPTET_TP4_PROVIDER "bsd" CACHE STRING
	"Which TP4 interface to compile: bsd, sunlink, tli or xti")
set_property(CACHE SEPTET_TP4_PROVIDER PROPERTY STRINGS bsd sunlink tli xti)
option(SEPTET_WITH_BIND  "Resolver has h_addrlist in <netdb.h>"    OFF)
option(SEPTET_WITH_PP    "X.400 attribute syntaxes from PP 5.3+"   OFF)
option(SEPTET_NOGOSIP    "Assume the TSEL alone selects a service" OFF)
option(SEPTET_DEBUG      "Compile ISODE's debugging support"       ON)

# ---------------------------------------------------------------------------
# Install paths
# ---------------------------------------------------------------------------
#
# compat/tailor.c compiles four of these in, as the initial values of
# isodebinpath and friends, and a tailor file may override them at run time.
#
# The trailing slash on each is load-bearing, not untidiness: _isodefile() in
# compat/isofiles.c joins a path to a filename with sprintf("%s%s", ...) and
# adds no separator of its own. config/linux.make spells them the same way.

include(GNUInstallDirs)

set(SEPTET_BINPATH  "${CMAKE_INSTALL_FULL_BINDIR}/")
set(SEPTET_SBINPATH "${CMAKE_INSTALL_FULL_SBINDIR}/")
# septet, not isode, and this is the line that draws the distinction the rest
# of the tree follows: what a system administrator sees is named for the fork,
# and what a compiler sees is not. So /etc/septet and /var/log/septet, but
# include/isode, libisode.a, and isotailor, isoservices and isoentities keeping
# their names inside the directory -- renaming those would be renaming the
# internals, and every #include <isode/psap.h> with them.
set(SEPTET_ETCPATH  "${CMAKE_INSTALL_FULL_SYSCONFDIR}/septet/")

# The same directory again, relative to the prefix, for install(DESTINATION).
# Two spellings of one place, and both are needed: the absolute one above is
# compiled into tailor.c and must be where the files actually end up at run
# time, while install() wants a relative path so that CMAKE_INSTALL_PREFIX and
# DESTDIR can be re-pointed -- for a staged package build, or for testing an
# install without writing to /usr/local. Set from the same variable, so they
# cannot drift.
set(SEPTET_ETCDIR "${CMAKE_INSTALL_SYSCONFDIR}/septet")

# Where the ASN.1 compilers look for the headers they have generated before.
# pepsy and pepy each compile one of these in as a fallback search path and
# take an environment variable of the same name ahead of it; the leading "."
# is how a module finds the tables it generated a moment ago.
set(SEPTET_INCDIRM   "${CMAKE_INSTALL_FULL_INCLUDEDIR}/isode")
set(SEPTET_PEPSYDIRM "${SEPTET_INCDIRM}/pepsy")
set(SEPTET_PEPYDIRM  "${SEPTET_INCDIRM}/pepy")

# And the same three relative to the prefix, for install(DESTINATION), for the
# reason SEPTET_ETCDIR exists above: the compiled-in path must be absolute and
# the install destination must not be, or DESTDIR and a scratch prefix stop
# working. Set from the same variable so the pair cannot drift.
set(SEPTET_INCDIR   "${CMAKE_INSTALL_INCLUDEDIR}/isode")
set(SEPTET_PEPSYDIR "${SEPTET_INCDIR}/pepsy")
set(SEPTET_PEPYDIR  "${SEPTET_INCDIR}/pepy")

# And where the prose goes. Spelled "septet" rather than taken from
# GNUInstallDirs, whose CMAKE_INSTALL_DOCDIR is share/doc/<PROJECT_NAME> and
# would give share/doc/Septet: the project is Septet in prose and septet as a
# path, and a package name is a path.
set(SEPTET_DOCDIRM "${CMAKE_INSTALL_FULL_DATAROOTDIR}/doc/septet")
set(SEPTET_DOCDIR  "${CMAKE_INSTALL_DATAROOTDIR}/doc/septet")

# ISODE logged under /tmp, which is world-writable and cleared on boot: fine
# for 1992 and for a tree you are debugging, wrong for anything a machine is
# expected to keep. /var/log/septet instead, and the legacy configs for the
# platforms still built by hand say the same, so the two builds do not drift.
#
# Logging is best-effort, which is what makes this safe to move: ll_open() in
# compat/logger.c returns NOTOK if it cannot open the file and the caller
# carries on, so a build run from a scratch prefix by a user who cannot write
# to /var/log loses its logs and nothing else. Point this elsewhere for that
# case -- it is a cache variable for exactly that -- or run the service
# managers' units, which create the directory.
#
# The trailing slash is load-bearing here too; see _isodefile() above.
set(SEPTET_LOGPATH "/var/log/septet/" CACHE STRING
	"Directory the programs write their logs to (keep the trailing slash)")

# ---------------------------------------------------------------------------
# The contract
# ---------------------------------------------------------------------------

include(SeptetConfigure)
include(SeptetLibrary)
include(SeptetGenerate)
include(SeptetMan)

# ---------------------------------------------------------------------------
# Code generators
# ---------------------------------------------------------------------------
#
# ISODE's own compilers -- pepy, pepsy, posy and rosy -- are built from this
# tree, but they are themselves written in yacc and lex, so a build needs a
# parser generator before it can build the ASN.1 compilers that generate the
# rest. bison in POSIX yacc mode and flex are what config/linux.make uses;
# cmake's FindBISON and FindFLEX are deliberately not: they impose their own
# output naming and prefix handling, and the grammars here are shared
# character for character with tiers 2 and 3, where the yacc is a real one.

find_program(SEPTET_YACC NAMES bison byacc yacc
	DOC "Parser generator, used in POSIX yacc mode")
find_program(SEPTET_LEX NAMES flex lex
	DOC "Lexer generator")

if(NOT SEPTET_YACC)
	message(FATAL_ERROR "Septet: no yacc found (bison, byacc or yacc).")
endif()
if(NOT SEPTET_LEX)
	message(FATAL_ERROR "Septet: no lex found (flex or lex).")
endif()

# ---------------------------------------------------------------------------
# Dialect
# ---------------------------------------------------------------------------
#
# gnu17, matching config/linux.make. Not a target but a floor: the tree is
# being moved to C89-with-prototypes (see plan.md, "Language dialect"), and
# until that conversion finishes the pre-standard code left in it needs a
# compiler that still accepts K&R definitions. gcc 14 defaults to C23, which
# does not, so the standard is pinned rather than inherited.
#
# -Wno-error=implicit-function-declaration is needed for the same reason: gcc
# 14 made that an error, and several hundred calls in the tree still reach
# functions declared nowhere. Each one is a real defect and each is being
# fixed; demoting it to a warning is what lets the build proceed meanwhile,
# and config/linux-dev.make is where the stricter settings live.

add_library(septet_common INTERFACE)

target_include_directories(septet_common INTERFACE
	"${PROJECT_BINARY_DIR}/h"	# generated config.h, first
	"${PROJECT_SOURCE_DIR}/h")

# When a supplier of the 4.4BSD netiso headers was found through pkg-config,
# its include directory goes here rather than into one module, because
# h/tp4.h includes <netiso/iso.h> and h/ is read by everything. Empty when
# the headers are already on the default path, which is the case on any
# system whose kernel provides them. See cmake/SeptetConfigure.cmake.
if(SEPTET_NETISO_INCLUDE_DIRS)
	target_include_directories(septet_common INTERFACE
		${SEPTET_NETISO_INCLUDE_DIRS})
endif()

target_compile_features(septet_common INTERFACE c_std_17)
target_compile_options(septet_common INTERFACE
	-Wno-error=implicit-function-declaration)

# PEPSY_REALS: compile the ASN.1 REAL support in pepsy's generated encoders
# and decoders. config/linux.make passes it in CFLAGS for every module, so it
# is a property of the build rather than of any one of them.
target_compile_definitions(septet_common INTERFACE PEPSY_REALS)

# ---------------------------------------------------------------------------
# Modules
# ---------------------------------------------------------------------------
#
# In dependency order, which ISODE's own makefiles also encode: acsap must
# precede rtsap and rosap, and everything generated by the ASN.1 compilers
# must follow them.

# h/ builds nothing. It is here for its install rules, which are h/Makefile's
# inst-all and nothing else.
add_subdirectory(h)

add_subdirectory(compat)
add_subdirectory(dirent)
add_subdirectory(tsap)
add_subdirectory(ssap)
add_subdirectory(psap)
add_subdirectory(pepsy)
add_subdirectory(pepy)
add_subdirectory(psap2)
add_subdirectory(acsap)
# After acsap and tsap, whose sources it compiles again against its own ps.py.
add_subdirectory(psap2-lpp)
# After acsap: libftam.a is an ACSE user.
add_subdirectory(ftam)
add_subdirectory(ftam2)
# The two gateways, which recompile ftam2's sources under -DBRIDGE.
add_subdirectory(ftam-ftp)
add_subdirectory(ftp-ftam)
add_subdirectory(vt)
add_subdirectory(rosap)
add_subdirectory(rtsap)
add_subdirectory(ronot)
add_subdirectory(rosy)
add_subdirectory(support)
add_subdirectory(imisc)
add_subdirectory(dsap)
add_subdirectory(quipu)

# ---------------------------------------------------------------------------
# The libraries
# ---------------------------------------------------------------------------
#
# Installed here rather than from each module, because which archives a
# release ships is one decision and not twenty-two. Programs and run-time
# tables are the other way round: those install from the directory that builds
# them, because the destination follows from what the thing is.
#
# ISODE installed thirteen of these and commented out libpepsy.a and
# libpepy.a, which is a 1992 economy -- an archive nobody had asked for cost
# disk that mattered then. All of them go in here: somebody writing an ASN.1
# tool against pepsy is exactly the person this fork is for, and a missing
# archive is a worse answer than an unused one.
#
# The names are cmake's, from the target names, so they are ISODE's too --
# with one exception. ISODE's compat library installs as libicompat.a, and
# this one is libcompat.a, because the target is named for its directory the
# way every other module's is. Nothing in tier 1 links it by name: it is
# merged into libisode.a, which is what a consumer asks for.

install(TARGETS
		compat dirent tsap ssap psap pepsy pepy psap2 acsap
		rosap rtsap ronot rosy isode
		psap2lpp ftam vt
		x500as dsapcommon dsapnet dsap dish
	ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
#
# enable_testing() belongs here rather than in tests/, so that ctest can be
# run from the build root. The tests themselves are Unity, and tests/Makefile
# builds and runs the same ones for tiers 2 and 3.

enable_testing()
add_subdirectory(tests)

# ---------------------------------------------------------------------------
# How it all gets started
# ---------------------------------------------------------------------------
#
# Units, rc.d scripts and the prose that goes with them. Last, because it
# substitutes the install paths the rest of this file has settled.

add_subdirectory(packaging)

# ---------------------------------------------------------------------------
# The other place the two builds meet
# ---------------------------------------------------------------------------
#
# h/config.h is one; the object lists are the other, and the riskier of the
# two, because each build compiles fine with its own copy and neither would
# notice them drifting. The manifest records what cmake actually used, and
# util/check-objs.py compares it against CFILES in each module's Makefile.

septet_write_manifest("${PROJECT_BINARY_DIR}/septet-objects.txt")

# ---------------------------------------------------------------------------
# Summary
# ---------------------------------------------------------------------------

message(STATUS "")
message(STATUS "Septet ${SEPTET_VERSION} (ISODE ${SEPTET_ISODE_VERSION}) on ${CMAKE_SYSTEM_NAME} "
	       "${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "  contract:   ${PROJECT_BINARY_DIR}/h/config.h")
message(STATUS "  compiler:   ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}")
message(STATUS "  build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  yacc:       ${SEPTET_YACC}")
message(STATUS "  lex:        ${SEPTET_LEX}")
message(STATUS "  config:     ${SEPTET_ETCPATH}")
message(STATUS "  logs:       ${SEPTET_LOGPATH}")
message(STATUS "  objects:    ${PROJECT_BINARY_DIR}/septet-objects.txt")
message(STATUS "  tests:      ctest --test-dir ${PROJECT_BINARY_DIR}")
message(STATUS "")
