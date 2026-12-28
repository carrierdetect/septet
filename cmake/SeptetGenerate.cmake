# SeptetGenerate.cmake - the code generators ISODE's build runs
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Three of them, in the order a build needs them: extract.sh unpacks a shared
# grammar into one tool's copy, yacc and lex turn that copy into C, and the
# resulting compiler turns ASN.1 into more C. The third is per-module and
# lives in the module's own CMakeLists.txt; the first two are here because
# every tool uses them the same way.

include_guard(GLOBAL)

# septet_extract(<output> INPUT <file.gnrc> MARKERS <name>...)
#
# <output> is written into the module's build directory, as the makefiles
# write it into the module's source directory.
function(septet_extract output)
	cmake_parse_arguments(ARG "" "INPUT" "MARKERS" ${ARGN})

	if(NOT ARG_INPUT OR NOT ARG_MARKERS)
		message(FATAL_ERROR
			"septet_extract(${output}): INPUT and MARKERS are "
			"both required")
	endif()

	if(IS_ABSOLUTE "${ARG_INPUT}")
		set(input "${ARG_INPUT}")
	else()
		set(input "${CMAKE_CURRENT_SOURCE_DIR}/${ARG_INPUT}")
	endif()

	add_custom_command(
		OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${output}"
		COMMAND "${CMAKE_COMMAND}"
			"-DSEPTET_EXTRACT_SH=${PROJECT_SOURCE_DIR}/util/extract.sh"
			"-DSEPTET_INPUT=${input}"
			"-DSEPTET_OUTPUT=${CMAKE_CURRENT_BINARY_DIR}/${output}"
			"-DSEPTET_MARKERS=${ARG_MARKERS}"
			-P "${PROJECT_SOURCE_DIR}/cmake/SeptetExtract.cmake"
		DEPENDS "${input}"
			"${PROJECT_SOURCE_DIR}/util/extract.sh"
			"${PROJECT_SOURCE_DIR}/cmake/SeptetExtract.cmake"
		COMMENT "extract.sh ${ARG_MARKERS} -> ${output}"
		VERBATIM)
endfunction()

# septet_yacc(<output.c> <input.y>)
#
# -y keeps bison in POSIX yacc mode, as config/<platform>.make does. It brings
# the -Wyacc warnings with it, about a hundred of them, and they stay on
# deliberately: each one names a construct a real yacc might refuse, and
# tiers 2 and 3 use real yaccs -- Plan 9 has its own and no bison at all. They
# are the only warning in this build that is about somewhere else.
function(septet_yacc output input)
	add_custom_command(
		OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${output}"
		COMMAND "${SEPTET_YACC}" -y
			-o "${CMAKE_CURRENT_BINARY_DIR}/${output}"
			"${CMAKE_CURRENT_BINARY_DIR}/${input}"
		DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${input}"
		COMMENT "yacc ${input}"
		VERBATIM)
endfunction()

# septet_lex(<output.c> <input.l>)
function(septet_lex output input)
	add_custom_command(
		OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${output}"
		COMMAND "${SEPTET_LEX}"
			-o "${CMAKE_CURRENT_BINARY_DIR}/${output}"
			"${CMAKE_CURRENT_BINARY_DIR}/${input}"
		DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${input}"
		COMMENT "lex ${input}"
		VERBATIM)
endfunction()
