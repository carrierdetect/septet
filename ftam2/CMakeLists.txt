# ftam2/CMakeLists.txt - ftamd and ftam, the FTAM responder and user agent
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Two programs over one directory, as ftam2/Makefile:56 and :91 have it:
# ftamd is the responder a peer connects to, ftam the interactive user agent
# that drives it. ftamsbr.c and the DOCS tables are in both, which is why
# they are named twice below rather than put in a library of their own --
# ISODE lists the objects twice too, and a two-member library for two
# programs in one directory earns nothing.
#
# The user agent's target is xftam, not ftam, because the library in ftam/
# has that name and cmake allows one target per name. The x prefix is
# ISODE's own answer to the same collision -- its rule builds xftam and then
# copies it to ftam -- and it is already how this build spells xpepsy, xpepy,
# xposy, xrosy and xdish. The install rule puts it back.

add_compile_definitions(PEPYPATH)

septet_pepsy(DOCS INPUT docs.py)

# -lcrypt, from ftam2/Makefile:22. Required rather than optional: ftamd
# authenticates with it, so a build without it would be a quietly different
# program. Separate from libc on both tier 1 platforms -- glibc keeps it in
# libcrypt, NetBSD in /usr/lib/libcrypt -- and checked rather than assumed,
# because ISODE's bare -lcrypt would have been a link error on a platform
# where it is not a library at all.
find_library(SEPTET_CRYPT_LIBRARY crypt)
if(NOT SEPTET_CRYPT_LIBRARY)
	message(FATAL_ERROR
		"ftam2 needs crypt(3), which is in no library this build "
		"can find. On Debian and its derivatives that is "
		"libcrypt-dev.")
endif()

# The DOCS tables as an object library, which is what ISODE's
#
#     DOCS-O = $(FTAM)DOCS_tables.o
#
# amounts to: both gateways in ftam-ftp/ and ftp-ftam/ link this directory's
# single object rather than compiling the tables again. They can share it
# because the generated tables do not test BRIDGE, where thirteen of the
# hand-written sources do -- 219 sites between them -- and those are
# therefore compiled once per program and not shared.
add_library(ftamdocs OBJECT
	"${CMAKE_CURRENT_BINARY_DIR}/DOCS_tables.c"
	"${CMAKE_CURRENT_BINARY_DIR}/DOCS-types.h")
target_link_libraries(ftamdocs PRIVATE septet_common ftam)
target_include_directories(ftamdocs PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")

add_executable(ftamd
	ftamd.c ftamsystem.c ftamd-manage.c ftamd-select.c ftamd-trans.c
	ftamsbr.c $<TARGET_OBJECTS:ftamdocs>)

add_executable(xftam
	ftam.c ftamuser.c ftam-assoc.c ftam-dir.c ftam-get.c ftam-glob.c
	ftam-ls.c ftam-mgmt.c ftam-put.c
	ftamsbr.c $<TARGET_OBJECTS:ftamdocs>)

foreach(prog ftamd xftam)
	target_link_libraries(${prog} PRIVATE
		ftam isode m "${SEPTET_CRYPT_LIBRARY}")
	target_include_directories(${prog} PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
endforeach()

# Installed names, from ftam2/Makefile:44 and :79. The responder goes in as
# iso.ftam, not ftamd: the prefix is how tsapd and isod find a responder for
# an incoming association, the same arrangement that puts the DSA in as
# ros.quipu. iso. marks an OSI listener where ros. marks a remote-operations
# one, and ftp-ftam/ uses a third, in., for the service that answers on the
# Internet side. The user agent is an ordinary program and installs as ftam,
# which is also why its target here had to be called something else.
install(PROGRAMS "$<TARGET_FILE:ftamd>"
	DESTINATION "${CMAKE_INSTALL_SBINDIR}" RENAME iso.ftam)
install(PROGRAMS "$<TARGET_FILE:xftam>"
	DESTINATION "${CMAKE_INSTALL_BINDIR}" RENAME ftam)

septet_man(ftam.1c ftamd.8c ftamusers.5)
