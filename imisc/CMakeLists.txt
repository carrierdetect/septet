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

add_executable(imiscd imiscd.c ryresponder.c ${imisc_generated})
target_compile_definitions(imiscd PRIVATE PERFORMER)

add_executable(imisc imisc.c ryinitiator.c ${imisc_generated})
target_compile_definitions(imisc PRIVATE INVOKER)

foreach(prog imiscd imisc)
	target_include_directories(${prog} PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
	target_link_libraries(${prog} PRIVATE isode m)
endforeach()

# IMISC-stubs.c is generated and not compiled, here or in ISODE. It is the
# skeleton a new service would start from, written out for the programmer to
# copy; the lint targets are the only thing that reads it.

# imiscd is deliberately not installed: ISODE installs only the client, and
# the responder is reached through isod's argv[0] dispatch rather than run
# directly.
install(TARGETS imisc
	RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
