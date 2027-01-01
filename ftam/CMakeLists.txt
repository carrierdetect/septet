# ftam/CMakeLists.txt - libftam.a, the File Transfer, Access and Management
# service (ISO 8571)
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Three ASN.1 modules rather than one, and they are not independent: ftam.py's
# FTAM_tables.c includes CONT-types.h and FADU-types.h, as ftam/Makefile:105
# records in that object's dependencies. Generation order does not matter --
# xpepsy reads only its own input -- but compilation does, so all three are
# listed as sources of the one library and cmake orders them.
#
# cont.py is ISO 8571-2's document types, fadu.py the file access data unit,
# ftam.py the protocol itself.

add_compile_definitions(PEPYPATH)

septet_pepsy(FTAM INPUT ftam.py)
septet_pepsy(FADU INPUT fadu.py)
septet_pepsy(CONT INPUT cont.py)

septet_library(ftam
	LINK acsap pepsy compat
	SOURCES
		ftamprovider.c ftamerror.c ftaminitiate.c ftamrespond.c
		ftamrelease1.c ftamrelease2.c ftamabort.c ftamgroup1.c
		ftamgroup2.c ftamaccess1.c ftamaccess2.c ftambulk.c
		ftambulk1.c ftambulk2.c ftamselect.c ftamtrace.c ftamacl.c
		ftamattr.c ftambits.c ftamchrg.c ftamconctl.c ftamdiag.c
		ftamfaduid.c ftampass.c ftamshare.c ftamlose.c ftamdocument.c
		ftamfdf.c
		"${CMAKE_CURRENT_BINARY_DIR}/FTAM_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/FTAM-types.h"
		"${CMAKE_CURRENT_BINARY_DIR}/FADU_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/FADU-types.h"
		"${CMAKE_CURRENT_BINARY_DIR}/CONT_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/CONT-types.h")

# PUBLIC, unlike every other module's, because h/fpkt.h -- which is 8.0's and
# global -- opens with #include "FTAM-types.h". Anything using the FTAM
# service therefore needs the directory those tables were generated into, and
# ftam2 and both gateways do. The alternative is ISODE's: copy the generated
# header into h/ and let every module's -I find it, which puts a build product
# in the source tree.
target_include_directories(ftam PUBLIC "${CMAKE_CURRENT_BINARY_DIR}")

# isodocuments, the FTAM document-type table, from ftam/Makefile:161. Easy to
# miss, since ftam/ installs a table where the other library directories
# install none, and missing it is not a build error: the programs start and
# then report
#
#     warning: local realstore has no support for unstructured text files
#
# because getisodocumentbyentry finds no table to read. Found by running
# xftam rather than by reading the Makefile.
install(FILES isodocuments DESTINATION "${SEPTET_ETCDIR}")

# The three modules' compiled interfaces and C structures, in the directory
# the installed xpepsy searches -- so that somebody's own ASN.1 can say
# "IMPORTS ... FROM FTAM" the way ftam2 and the gateways do. ISODE installs
# the same six from ftam/Makefile's HEADERS.
install(FILES
		"${CMAKE_CURRENT_BINARY_DIR}/CONT.ph"
		"${CMAKE_CURRENT_BINARY_DIR}/CONT-types.h"
		"${CMAKE_CURRENT_BINARY_DIR}/FADU.ph"
		"${CMAKE_CURRENT_BINARY_DIR}/FADU-types.h"
		"${CMAKE_CURRENT_BINARY_DIR}/FTAM.ph"
		"${CMAKE_CURRENT_BINARY_DIR}/FTAM-types.h"
	DESTINATION "${SEPTET_PEPSYDIR}")

septet_man(libftam.3n isodocuments.5)
