# ftam-ftp/CMakeLists.txt - ftamd-ftp, an FTAM responder that speaks FTP
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# A gateway inward: it answers FTAM on the OSI side and acts as an FTP client
# on the other, so an FTAM initiator can reach an ordinary FTP server. Its own
# three sources are the FTP client; everything FTAM comes from ftam2/,
# recompiled here rather than shared, because -DBRIDGE changes thirteen of
# those files.
#
# This is the responder half of ftam2 -- the same five sources ftamd is built
# from -- plus ftp.c, ftp_lib.c and ftp_var.c. ftp-ftam/ is the mirror image.

add_executable(ftamd-ftp
	ftp.c ftp_lib.c ftp_var.c
	"${PROJECT_SOURCE_DIR}/ftam2/ftamd.c"
	"${PROJECT_SOURCE_DIR}/ftam2/ftamsystem.c"
	"${PROJECT_SOURCE_DIR}/ftam2/ftamd-manage.c"
	"${PROJECT_SOURCE_DIR}/ftam2/ftamd-select.c"
	"${PROJECT_SOURCE_DIR}/ftam2/ftamd-trans.c"
	"${PROJECT_SOURCE_DIR}/ftam2/ftamsbr.c"
	$<TARGET_OBJECTS:ftamdocs>)

# -DBRIDGE and -I$(FTAM), from ftam-ftp/Makefile:23. The include path is what
# lets the ftam2 sources find their own private headers while being compiled
# from here, and ftam2's binary directory carries the DOCS types the tables
# were generated with.
# PEPYPATH as well as BRIDGE. The generated headers choose between "psap.h"
# and <isode/psap.h> on it, so every directory that compiles one needs it --
# including this one, which compiles none of its own but includes ftam2's
# DOCS-types.h through the sources it borrows. Without it the build asks for
# the installed tree and fails before anything is linked.
target_compile_definitions(ftamd-ftp PRIVATE BRIDGE PEPYPATH)
target_include_directories(ftamd-ftp PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}"
	"${PROJECT_SOURCE_DIR}/ftam2"
	"${PROJECT_BINARY_DIR}/ftam2")
target_link_libraries(ftamd-ftp PRIVATE ftam isode m)

# ftam-ftp/Makefile:56
install(PROGRAMS "$<TARGET_FILE:ftamd-ftp>"
	DESTINATION "${CMAKE_INSTALL_SBINDIR}" RENAME iso.ftam-ftp)

septet_man(ftamd-ftp.8c)
