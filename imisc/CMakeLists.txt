# imisc/CMakeLists.txt - the ROS-based miscellaneous services
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# A small client and server for the ISO equivalents of finger, date and the
# like, and the only module where all three generators run in sequence:
#
#   imisc.ry --xrosy--> IMISC-asn.py --xpepsy--> IMISC_tables.c
#                  \--> IMISC-ops.c, IMISC-ops.h, IMISC-stubs.c
#
# IMISC-ops.c is compiled twice, once for each side of the conversation, and
# the generated stubs select between them with INVOKER and PERFORMER. ISODE
# compiles it, renames the object and compiles it again; here the source goes
# straight into both programs, each with its own definition.

add_compile_definitions(PEPYPATH)

septet_rosy(IMISC INPUT imisc.ry MODULE IMISC-asn.py)
septet_pepsy(IMISC INPUT "${CMAKE_CURRENT_BINARY_DIR}/IMISC-asn.py")

set(imisc_generated
	"${CMAKE_CURRENT_BINARY_DIR}/IMISC-ops.c"
	"${CMAKE_CURRENT_BINARY_DIR}/IMISC-ops.h"
	"${CMAKE_CURRENT_BINARY_DIR}/IMISC_tables.c"
	"${CMAKE_CURRENT_BINARY_DIR}/IMISC-types.h")

# The generated four as an object library, compiled once, rather than named
# in both programs below. Listing one custom command's output in two targets
# of the same directory is a race with the Makefile generator, which writes
# the rule into each target's build.make: with -j2 both ran xpepsy at the same
# time, in the same working directory, over the same temporary file --
#
#     [ 89%] xpepsy IMISC-asn.py
#     [ 90%] xpepsy IMISC-asn.py
#     type ObjectDescriptor: unable to read file IMISC-t.tmp
#     *** [imisc/IMISC_tables.c] Error code 1
#
# -- which failed a NetBSD CI build after months of passing, the build graph
# having changed enough to lose the dice roll. It is luck, not FTAM, and it
# was latent from the day imisc was wired up.
#
# One object serves both because none of the four tests PERFORMER or INVOKER;
# those two macros reach only the hand-written sources, which stay per
# program. Checked, not assumed -- the generated files were grepped for both.
#
# pepsy/, pepy/ and rosy/ were audited for the same shape and are clean: each
# has one consuming target, the second mention being set_source_files_properties
# or the custom command's own OUTPUT.
add_library(imisc_asn OBJECT ${imisc_generated})
target_include_directories(imisc_asn PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
# pepsy, for the same reason psap2 gives: everything pepsy generates includes
# its UNIV-types.h, and linking pepsy is what carries the directory holding
# it. The two programs got it from libisode.a; an object library has to ask.
target_link_libraries(imisc_asn PRIVATE septet_common pepsy)

add_executable(imiscd imiscd.c ryresponder.c $<TARGET_OBJECTS:imisc_asn>)
target_compile_definitions(imiscd PRIVATE PERFORMER)

add_executable(imisc imisc.c ryinitiator.c $<TARGET_OBJECTS:imisc_asn>)
target_compile_definitions(imisc PRIVATE INVOKER)

foreach(prog imiscd imisc)
	target_include_directories(${prog} PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
	target_link_libraries(${prog} PRIVATE isode m)
endforeach()

# IMISC-stubs.c is generated and not compiled, here or in ISODE. It is the
# skeleton a new service would start from, written out for the programmer to
# copy; the lint targets are the only thing that reads it.

# The responder installs as ros.imisc, which is what isoservices names for
# TSAP selector #518, "tsap/isode miscellany" -- the ros. prefix being how
# tsapd finds a responder for an application context, as with ros.quipu.
#
# An earlier version of this file said imiscd was "deliberately not installed:
# ISODE installs only the client". That was wrong, and the mistake is worth
# keeping a note of: imisc/Makefile:45 installs it as $(SBINDIR)$(ROS)imisc
# with ROS = ros. set on line 29, so ISODE has always installed it under a
# name that does not contain the string "imiscd". Grepping the makefile for
# the target's name found nothing and the wrong conclusion followed. The
# effect was an installed tree whose isoservices named a program that was not
# there, so the one service ISODE ships for testing a live stack end to end
# could not answer.
install(TARGETS imisc
	RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

install(PROGRAMS "$<TARGET_FILE:imiscd>"
	DESTINATION "${CMAKE_INSTALL_SBINDIR}" RENAME ros.imisc)

septet_man(imisc.1c imiscd.8c)
