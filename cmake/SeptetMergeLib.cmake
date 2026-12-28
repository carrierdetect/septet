# SeptetMergeLib.cmake - fold several archives into one
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Run with cmake -P, not included.
#
# libisode.a is not a library in its own right: it is the thirteen module
# libraries in one archive, so that a program outside the tree links -lisode
# and nothing else. ISODE builds it by extracting every member of every
# library into a scratch directory and re-archiving them in batches.
#
# This does the same thing through ar's MRI scripting instead, which never
# unpacks anything. That matters for more than tidiness: extraction flattens
# the members into one directory, so two libraries holding a member of the
# same name would silently lose one, and librosy.a alone holds five duplicate
# definitions on purpose.
#
# Required: SEPTET_AR, SEPTET_OUTPUT, SEPTET_INPUTS (a ;-list of archives)
# Optional: SEPTET_RANLIB

foreach(var SEPTET_AR SEPTET_OUTPUT SEPTET_INPUTS)
	if(NOT DEFINED ${var})
		message(FATAL_ERROR "SeptetMergeLib: ${var} not set")
	endif()
endforeach()

set(script "addlib ${SEPTET_OUTPUT}\n")
foreach(lib IN LISTS SEPTET_INPUTS)
	if(NOT EXISTS "${lib}")
		message(FATAL_ERROR "SeptetMergeLib: no such archive: ${lib}")
	endif()
	string(APPEND script "addlib ${lib}\n")
endforeach()

# The output is read back in as the first addlib so that whatever it already
# holds -- the version stamp cmake has just archived into it -- survives.
set(merged "${SEPTET_OUTPUT}.merged")
set(mri "${SEPTET_OUTPUT}.mri")
file(WRITE "${mri}" "create ${merged}\n${script}save\nend\n")

execute_process(
	COMMAND "${SEPTET_AR}" -M
	INPUT_FILE "${mri}"
	RESULT_VARIABLE rc
	ERROR_VARIABLE err)

if(NOT rc EQUAL 0)
	message(FATAL_ERROR "ar -M failed (${rc}): ${err}")
endif()

file(RENAME "${merged}" "${SEPTET_OUTPUT}")
file(REMOVE "${mri}")

if(DEFINED SEPTET_RANLIB AND SEPTET_RANLIB)
	execute_process(COMMAND "${SEPTET_RANLIB}" "${SEPTET_OUTPUT}"
			RESULT_VARIABLE rc ERROR_VARIABLE err)
	if(NOT rc EQUAL 0)
		message(FATAL_ERROR "ranlib failed (${rc}): ${err}")
	endif()
endif()
