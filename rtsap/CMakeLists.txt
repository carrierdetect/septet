# rtsap/CMakeLists.txt - librtsap.a, the reliable transfer service
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>

# PEPYPATH, for every target in this directory, as config/<platform>.make
# puts it in OPTIONS. It selects the in-tree spelling of the includes that
# pepsy writes into each generated header: without it they read
# <isode/psap.h>, the installed form, which only resolves after make install.
add_compile_definitions(PEPYPATH)

septet_pepsy(RTS INPUT rts.py)

septet_library(rtsap
	LINK pepsy acsap psap2 psap compat
	SOURCES
		rtsaperror.c rtsappturn.c rtsapgturn.c rtsaptrans.c
		rtsapwait.c rtsapasync.c rtsapselect.c rtsaplose.c
		rtsapdtrans.c rtsaputrans.c
		rt2psrespond.c rt2psinitiat.c rt2psabort.c
		rt2psreleas1.c rt2psreleas2.c rt2ps.c
		rt2ssexec.c rt2ssrespond.c rt2ssinitiat.c
		rt2ssreleas1.c rt2ssreleas2.c rt2ss.c
		"${CMAKE_CURRENT_BINARY_DIR}/RTS_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/RTS-types.h")

septet_man(librtsap.3n)
