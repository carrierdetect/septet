# dsap/CMakeLists.txt - libdsap.a, the X.500 directory library
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# libdsap.a is to the directory what libisode.a is to the stack: three module
# libraries folded into one archive, because a program outside this tree is
# documented to link -ldsap and nothing else.
#
#   x500as       the eight ASN.1 modules, compiled by xpepsy
#   dsapcommon   names, attributes, syntaxes, the cache, tailoring
#   dsapnet      the DAP and DSP provider and the DUA stubs
#
# ISODE builds it with the same version.sh/ar dance as libisode, and in the
# same order; that order is kept here so the archive's member order matches a
# tier 2 or tier 3 build of the same tree.
#
# Not built here, and not forgotten: ufnrc and the oidtable and dsaptailor
# files are data this library reads at run time, installed rather than
# compiled. They arrive with the install target in phase 6, along with
# support/'s own tables.

add_subdirectory(x500as)
add_subdirectory(common)
add_subdirectory(net)

set(SEPTET_DSAP_PARTS x500as dsapcommon dsapnet)

septet_version_stamp(dsap stamp ${SEPTET_DSAP_PARTS})

add_library(dsap STATIC "${stamp}")
target_link_libraries(dsap PRIVATE septet_common)
add_dependencies(dsap ${SEPTET_DSAP_PARTS})

# PRIVATE above for the same reason as libisode: the merged archive already
# holds every member, so linking the parts beside it would offer the linker
# two copies of each. What the parts carry that is still wanted -- the
# generated headers, and PEPYPATH to choose their in-tree spelling -- is
# restated as INTERFACE here.
# The x500as source directory is here because the generated headers end with
# #include "<module>-cdefs.h"; see the note in x500as/CMakeLists.txt.
target_include_directories(dsap INTERFACE
	"${PROJECT_BINARY_DIR}/h"
	"${PROJECT_SOURCE_DIR}/h"
	"${PROJECT_BINARY_DIR}/dsap/x500as"
	"${PROJECT_SOURCE_DIR}/dsap/x500as"
	"${PROJECT_BINARY_DIR}/pepsy"
	"${PROJECT_BINARY_DIR}/acsap")
target_compile_definitions(dsap INTERFACE PEPYPATH)

set(dsap_parts_files "")
foreach(part IN LISTS SEPTET_DSAP_PARTS)
	list(APPEND dsap_parts_files "$<TARGET_FILE:${part}>")
endforeach()

add_custom_command(TARGET dsap POST_BUILD
	COMMAND "${CMAKE_COMMAND}"
		"-DSEPTET_AR=${CMAKE_AR}"
		"-DSEPTET_RANLIB=${CMAKE_RANLIB}"
		"-DSEPTET_OUTPUT=$<TARGET_FILE:dsap>"
		"-DSEPTET_INPUTS=${dsap_parts_files}"
		-P "${PROJECT_SOURCE_DIR}/cmake/SeptetMergeLib.cmake"
	COMMENT "Merging three libraries into libdsap.a"
	VERBATIM)

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
#
# The directory side's tailoring and its object identifier tables. ISODE's
# makefile also installs ufnrc and ufnrc.old, which are not in this tree --
# noted rather than invented.

install(FILES dsaptailor oidtable.at oidtable.gen oidtable.oc
	DESTINATION "${SEPTET_ETCDIR}")
