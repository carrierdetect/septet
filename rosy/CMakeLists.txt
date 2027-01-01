# rosy/CMakeLists.txt - the remote operations stub compiler, and its runtime
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# rosy reads a .ry file -- a remote operations interface -- and writes the
# ASN.1 and the stubs for it. Like pepy and pepsy it is yacc and lex, and it
# shares their grammar: yacc.y and lex.l come out of pepy's .gnrc files and
# rosy-defs.h out of pepsy's, all under the ROSY marker.
#
# It also compiles one source belonging to pepy, pepy_misc.c, rather than
# linking pepy's object -- ISODE does the same, with rosy's flags. That file
# includes "pepy.h", which is generated into pepy's build directory, so the
# compile needs that directory on its include path and has to wait for pepy.

septet_extract(yacc.y     INPUT "${PROJECT_SOURCE_DIR}/pepy/yacc.y.gnrc"
	MARKERS ROSY)
septet_extract(lex.l      INPUT "${PROJECT_SOURCE_DIR}/pepy/lex.l.gnrc"
	MARKERS ROSY)
septet_extract(rosy-defs.h INPUT "${PROJECT_SOURCE_DIR}/pepsy/pepsy.h.gnrc"
	MARKERS ROSY)

# Expect 20 shift/reduce and 9 reduce/reduce conflicts; same grammar as pepy.
septet_yacc(yacc.c yacc.y)
septet_lex(lex.c lex.l)

set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/yacc.c"
	PROPERTIES OBJECT_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lex.c")

septet_version_stamp(rosy stamp
	rosy.c "${PROJECT_SOURCE_DIR}/pepy/pepy_misc.c")

add_executable(xrosy
	rosy.c
	"${CMAKE_CURRENT_BINARY_DIR}/yacc.c"
	"${CMAKE_CURRENT_BINARY_DIR}/rosy-defs.h"
	"${PROJECT_SOURCE_DIR}/pepy/pepy_misc.c"
	"${stamp}")

# rosy reaches into both of the other compilers' generated headers, which is
# invisible in ISODE's build because they are generated beside their sources:
# pepy_misc.c includes "pepy.h", and rosy.c includes "../pepsy/pass2.h",
# which includes "pepsydefs.h". Both are extracted from .gnrc files, so both
# live in a build directory here and both have to be named.
target_include_directories(xrosy PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}"
	"${CMAKE_CURRENT_BINARY_DIR}"
	"${PROJECT_BINARY_DIR}/pepy"		# pepy.h
	"${PROJECT_BINARY_DIR}/pepsy")		# pepsydefs.h
target_link_libraries(xrosy PRIVATE psap compat m)
add_dependencies(xrosy pepy_front xpepsy)

# ---------------------------------------------------------------------------
# librosy.a
# ---------------------------------------------------------------------------
#
# Every source goes in twice: once as it stands, and once with
# PEPSY_VERSION=2, which makes h/rosy.h rename its entry points and swap the
# function-pointer members of struct RyOperation for pepsy table references.
# One library serves both the old pepy-generated stubs and the pepsy ones.
#
# ISODE expresses the second copy by linking each source to a p-<name>.c,
# compiling that, and deleting it again -- twenty-eight rules, and the reason
# there was a tools/ln in the Plan 9 port at all. cmake names objects after
# the target that builds them, so the same thing is two target definitions
# with different definitions and no copying.
#
# Note that the two halves do define five symbols in common -- PRyDsError,
# PRyDsResult, PRyOpInvoke, PRyWait and PRyWaitAux appear in both a p- object
# and a plain one. That is how ISODE's own archive is built; an archive may
# hold duplicate definitions, and the linker takes the first member that
# resolves what it is looking for.

set(rosy_sources
	rystub.c rydiscard.c ryoper.c ryopinvoke.c rygenid.c
	rydispatch.c rydsresult.c rydserror.c rydsurej.c
	rywait.c ryopblock.c rydsblock.c ryfind.c rylose.c)

add_library(rosy_pepsy OBJECT ${rosy_sources})
target_compile_definitions(rosy_pepsy PRIVATE PEPSY_VERSION=2)
target_include_directories(rosy_pepsy PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(rosy_pepsy PRIVATE septet_common)

# NO_STAMP: rosyvrsn.o is linked into xrosy above, as ISODE links it.
septet_library(rosy
	NO_STAMP
	LINK psap compat
	SOURCES ${rosy_sources} $<TARGET_OBJECTS:rosy_pepsy>)

add_dependencies(rosy rosy_pepsy)

install(PROGRAMS "$<TARGET_FILE:xrosy>"
	DESTINATION "${CMAKE_INSTALL_BINDIR}" RENAME rosy)

septet_man(rosy.1 librosy.3n)
