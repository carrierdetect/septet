# rosap/CMakeLists.txt - librosap.a, the remote operations service
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>

# PEPYPATH, for every target in this directory, as config/<platform>.make
# puts it in OPTIONS. It selects the in-tree spelling of the includes that
# pepsy writes into each generated header: without it they read
# <isode/psap.h>, the installed form, which only resolves after make install.
add_compile_definitions(PEPYPATH)

septet_pepsy(ROS INPUT ros.py)

septet_library(rosap
	LINK pepsy acsap psap2 psap compat
	SOURCES
		rosaperror.c rosapinvoke.c rosapresult.c
		rosapuerror.c rosapureject.c rosapintr.c
		rosapwait.c rosapservice.c rosapapdu.c
		rosapasync.c rosapselect.c rosaplose.c
		ro2rts.c ro2ps.c
		ro2ssexec.c ro2ssrespond.c ro2ssinitiat.c
		ro2ssreleas1.c ro2ssreleas2.c ro2ss.c ro2ssthorn.c
		"${CMAKE_CURRENT_BINARY_DIR}/ROS_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/ROS-types.h")

septet_man(librosap.3n)
