# acsap/CMakeLists.txt - libacsap.a, the association control service
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Four ASN.1 modules, not one: the current ACSE, the superseded one, and the
# two halves of the directory service element. ISODE builds acsap before
# rtsap and rosap, which both depend on it -- a sequencing trap this port
# already hit once.

# PEPYPATH, for every target in this directory, as config/<platform>.make
# puts it in OPTIONS. It selects the in-tree spelling of the includes that
# pepsy writes into each generated header: without it they read
# <isode/psap.h>, the installed form, which only resolves after make install.
add_compile_definitions(PEPYPATH)

septet_pepsy(ACS  INPUT acs.py)

# OACS is the pre-1988 ACSE, whose generated decoders would otherwise collide
# with the current one's name for name. ISODE renames them with sed after
# generating; this does the same thing and nothing more.
septet_pepsy(OACS INPUT acsold.py SUBST decode_ parse_)

septet_pepsy(DSE  INPUT dse.py)
septet_pepsy(DASE INPUT dase.py)

# Note that PYFILES in Makefile lists ns.py, which does not exist in this
# tree and has no rule, and omits dase.py, which has both. The variable is
# used by the grind and lint targets only, so the error has never shown. Left
# as found; doc/macros.md is where this kind of thing is tracked.

septet_library(acsap
	LINK pepy pepsy psap tsap compat
	SOURCES
		acsaprovider.c acsapblock.c acsaperror.c acsaplose.c
		acsaprespond.c acsapinitiat.c
		acsapreleas1.c acsapreleas2.c acsapreleas3.c
		acsapabort1.c acsapabort2.c
		acsapfindpci.c acsapaddr.c acsapdse.c aetdase.c
		isoalias.c acsapstub.c aetseq.c isoentity.c
		oid2aei.c sprintaei.c
		is2paddr.c is2saddr.c is2taddr.c
		acserver1.c acserver2.c dse-c.c
		"${CMAKE_CURRENT_BINARY_DIR}/ACS_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/ACS-types.h"
		"${CMAKE_CURRENT_BINARY_DIR}/OACS_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/OACS-types.h"
		"${CMAKE_CURRENT_BINARY_DIR}/DSE_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/DSE-types.h"
		"${CMAKE_CURRENT_BINARY_DIR}/DASE_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/DASE-types.h")

target_include_directories(acsap PUBLIC "${CMAKE_CURRENT_BINARY_DIR}")

# acsaptest includes pepsy's UNIV-types.h by its bare name, which it finds
# because libpepsy carries its build directory along the link.
add_executable(acsaptest acsaptest.c)
target_include_directories(acsaptest PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(acsaptest PRIVATE
	acsap pepy pepsy psap tsap compat m)

# ACS, the ACSE abstract syntax, goes into the installed pepsy directory
# although ISODE installs no generated header from here at all. It has to:
# <isode/fpkt.h> is a public header, it includes the generated FTAM-types.h,
# and FTAM-types.h ends with #include "ACS-types.h" -- resolved against its
# own directory, which is why one directory holding all of them works and why
# leaving this pair out left FTAM's headers uncompilable outside the tree.
# Measured by compiling tests/install/consumer.c against a staged install,
# which is what util/check-install.sh does.
#
# OACS, DSE and DASE are not installed. Nothing in the public headers reaches
# them, and an ASN.1 module importing FROM them is a module for the 1984
# ACSE, the directory-service stub or its daemon -- none of which this tree
# builds a responder for.
install(FILES
		"${CMAKE_CURRENT_BINARY_DIR}/ACS.ph"
		"${CMAKE_CURRENT_BINARY_DIR}/ACS-types.h"
	DESTINATION "${SEPTET_PEPSYDIR}")

# acsap/dased.8c is left out: dased, the DSE daemon, is not built here. It
# belongs with the directory-service lookup that acsapaddr.c reaches for when
# ns_enabled is set, which is the same machinery issue #10 traces.
septet_man(libacsap.3n)
