# ronot/CMakeLists.txt - libronot.a, remote operations notation
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Makefile lists RONOT_tables.c in CFILES rather than beside it as the other
# four modules do. Same thing either way; the list here follows the shape
# used everywhere else.

# PEPYPATH, for every target in this directory, as config/<platform>.make
# puts it in OPTIONS. It selects the in-tree spelling of the includes that
# pepsy writes into each generated header: without it they read
# <isode/psap.h>, the installed form, which only resolves after make install.
add_compile_definitions(PEPYPATH)

septet_pepsy(RONOT INPUT ronot.py)

septet_library(ronot
	LINK pepsy rosap acsap psap compat
	SOURCES
		ronotbind1.c ronotbind2.c
		ronotunbind1.c ronotunbind2.c
		ronotabort.c ronotlose.c
		"${CMAKE_CURRENT_BINARY_DIR}/RONOT_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/RONOT-types.h")
