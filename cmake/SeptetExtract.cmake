# SeptetExtract.cmake - run util/extract.sh over one .gnrc file
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Run with cmake -P, not included. extract.sh is ISODE's own preprocessor, and
# the reason pepy, pepsy, posy, rosy and mosy can share one grammar and one
# lexer: a .gnrc file carries every tool's version of the source, each stretch
# wrapped in %BEGIN(TOOL)% and %END(TOOL)%, and extract.sh keeps the stretches
# belonging to the tools it is named and deletes the rest.
#
# It reads stdin and writes stdout, which add_custom_command cannot redirect,
# so it is driven from here instead -- the same reason SeptetVersionStamp.cmake
# exists.
#
# Required: SEPTET_EXTRACT_SH, SEPTET_INPUT, SEPTET_OUTPUT, SEPTET_MARKERS

foreach(var SEPTET_EXTRACT_SH SEPTET_INPUT SEPTET_OUTPUT SEPTET_MARKERS)
	if(NOT DEFINED ${var})
		message(FATAL_ERROR "SeptetExtract: ${var} not set")
	endif()
endforeach()

get_filename_component(outdir "${SEPTET_OUTPUT}" DIRECTORY)
file(MAKE_DIRECTORY "${outdir}")

execute_process(
	COMMAND /bin/sh "${SEPTET_EXTRACT_SH}" ${SEPTET_MARKERS}
	INPUT_FILE "${SEPTET_INPUT}"
	OUTPUT_FILE "${SEPTET_OUTPUT}"
	RESULT_VARIABLE rc
	ERROR_VARIABLE err)

if(NOT rc EQUAL 0)
	message(FATAL_ERROR
		"extract.sh ${SEPTET_MARKERS} < ${SEPTET_INPUT} failed "
		"(${rc}): ${err}")
endif()

# extract.sh is a sed script and will happily produce nothing at all: a
# mistyped marker deletes every block and leaves an empty file, which then
# fails hundreds of lines later as a syntax error in a generated parser. Check
# here, where the message can name the cause.
file(SIZE "${SEPTET_OUTPUT}" bytes)
if(bytes EQUAL 0)
	message(FATAL_ERROR
		"extract.sh produced an empty ${SEPTET_OUTPUT}. Check the "
		"markers (${SEPTET_MARKERS}) against the %BEGIN(...)% names "
		"in ${SEPTET_INPUT}.")
endif()

file(READ "${SEPTET_OUTPUT}" text)
if(text MATCHES "%(BEGIN|END)\\(")
	message(FATAL_ERROR
		"${SEPTET_OUTPUT} still carries %BEGIN% or %END% markers, so "
		"extract.sh did not process it.")
endif()
