# SeptetVersionStamp.cmake - run util/version.sh for one module
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Run with cmake -P, not included. Every ISODE library carries a
# <module>vrsn.o holding a string that names the module, its version, a build
# counter, the host it was built on and the date -- the thing "tsapd -v"
# prints. util/version.sh writes that string to stdout and keeps the counter
# in version.major, version.minor and version.local beside itself.
#
# Two things make this awkward enough to need its own script. The counter
# files are read and written in the current directory, so the script has to be
# run somewhere other than the source tree or a build will dirty the checkout;
# and the string goes to stdout, which add_custom_command cannot redirect,
# whereas execute_process can.
#
# Required: SEPTET_MODULE, SEPTET_VERSION_SH, SEPTET_SOURCE_DIR,
#           SEPTET_STAMP_DIR, SEPTET_OUTPUT

foreach(var SEPTET_MODULE SEPTET_VERSION_SH SEPTET_SOURCE_DIR
	    SEPTET_STAMP_DIR SEPTET_OUTPUT)
	if(NOT DEFINED ${var})
		message(FATAL_ERROR "SeptetVersionStamp: ${var} not set")
	endif()
endforeach()

file(MAKE_DIRECTORY "${SEPTET_STAMP_DIR}")

# Seed the counter from the checked-in one, so a cmake build reports the same
# major.minor as a makefile build of the same tree rather than starting over
# at 0.1. Only on the first run: after that the build directory owns its own
# count, which is what makes consecutive builds distinguishable.
foreach(f version.major version.minor)
	if(NOT EXISTS "${SEPTET_STAMP_DIR}/${f}"
	   AND EXISTS "${SEPTET_SOURCE_DIR}/${f}")
		configure_file("${SEPTET_SOURCE_DIR}/${f}"
			       "${SEPTET_STAMP_DIR}/${f}" COPYONLY)
	endif()
endforeach()

execute_process(
	COMMAND /bin/sh "${SEPTET_VERSION_SH}" "${SEPTET_MODULE}"
	WORKING_DIRECTORY "${SEPTET_STAMP_DIR}"
	OUTPUT_FILE "${SEPTET_OUTPUT}"
	RESULT_VARIABLE rc
	ERROR_VARIABLE err)

if(NOT rc EQUAL 0)
	message(FATAL_ERROR
		"version.sh ${SEPTET_MODULE} failed (${rc}): ${err}")
endif()

# version.sh builds the string from two halves, an awk printf with no newline
# and a following echo. If either half is lost the result is a C file with an
# unterminated string literal, which has happened before -- it is how the
# Plan 9 hostname bug in version.sh was found. Check the shape here, where the
# error names the cause, rather than letting the compiler report it 200 lines
# into a header.
file(READ "${SEPTET_OUTPUT}" stamp)
if(NOT stamp MATCHES "^char \\*${SEPTET_MODULE}version = \"[^\"\n]*\";")
	message(FATAL_ERROR
		"version.sh ${SEPTET_MODULE} produced no usable stamp:\n"
		"${stamp}")
endif()
