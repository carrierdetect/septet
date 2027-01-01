# vt/CMakeLists.txt - vtd and vt, the ISO 9040/9041 virtual terminal
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# The last of ISODE's own applications to be wired up, and the only one whose
# ASN.1 goes through xpepy rather than xpepsy: ten modules, each spelled out
# in vt/Makefile with -o so that bk_content.py becomes BK_CONTENT.c.
#
# vtd is the daemon, vt the client. They share nine hand-written sources and
# the ten generated ones, and each supplies its own vt_setmode -- the real one
# in vtd.c, an empty one in vt.c, since the client has no terminal mode to
# change. That is why those two files are program sources and not library
# members: the library's map.c and vtuser.c call the function and each program
# answers it differently.

add_compile_definitions(PEPYPATH)

set(vt_modules
	bk_content rcv_asq rcv_asr rcv_text rcv_udq
	send_asq send_asr send_text send_udq print_vt)

foreach(module IN LISTS vt_modules)
	string(TOUPPER "${module}" upper)
	septet_pepy_compile(${module} OUTPUT ${upper}.c)
	list(APPEND vt_generated "${CMAKE_CURRENT_BINARY_DIR}/${upper}.c")
endforeach()

# One archive holding all nineteen objects, where ISODE's libvt.a holds only
# the ten generated ones and leaves the nine in $(OFILES) on each program's
# link line. The closure each program ends up with is identical either way,
# and the object manifest still matches CFILES, because the generated ten are
# recorded as generated and dropped from both sides of the comparison.
septet_library(vt
	LINK acsap pepy compat
	SOURCES
		vtpm.c vtpm_var.c vtuser.c vt_telnet.c map.c
		actions1.c actions5.c states1.c states5.c
		${vt_generated})

# -lutil for forkpty and logwtmp, which vtd.c calls at :213 and :732. Both are
# 1992's -- the file carries a /dev/ptyp0 scanning loop beside them for
# platforms that had no forkpty -- and both are outside libc on each tier 1
# platform. Checked rather than named, since -lutil is not universal.
find_library(SEPTET_UTIL_LIBRARY util)
if(NOT SEPTET_UTIL_LIBRARY)
	message(FATAL_ERROR
		"vtd needs forkpty(3) and logwtmp(3), which are in no library "
		"this build can find.")
endif()

# xvt, not vt, because the library above has that name. Same collision as
# ftam2's, answered the same way, and ISODE's own rule is spelled xvt too.
add_executable(vtd vtd.c)
add_executable(xvt vt.c)

target_link_libraries(vtd PRIVATE vt isode m "${SEPTET_UTIL_LIBRARY}")
target_link_libraries(xvt PRIVATE vt isode m)

foreach(prog vtd xvt)
	target_include_directories(${prog} PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
endforeach()

# vt/Makefile:46 and :81. iso.vt for the daemon, the same prefix FTAM's
# responder takes, so tsapd and isod can find it for an incoming association.
install(PROGRAMS "$<TARGET_FILE:vtd>"
	DESTINATION "${CMAKE_INSTALL_SBINDIR}" RENAME iso.vt)
install(PROGRAMS "$<TARGET_FILE:xvt>"
	DESTINATION "${CMAKE_INSTALL_BINDIR}" RENAME vt)

septet_man(vt.1c vtd.8c)
