# SeptetGlobCheck.cmake - assert how many files a generator produced
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Run with cmake -P, not included.
#
# pepy splits its output across one file per ASN.1 definition, named
# <base>-01.c upwards, and the count is not known until it has run. ISODE's
# makefile copes by recursing into a second make over /bin/ls; cmake cannot,
# because a target's sources must be known when the build files are written.
#
# So the count is declared in the module's CMakeLists.txt and checked here.
# Declaring too many is caught by cmake itself, which fails when a promised
# output does not appear. Declaring too few is what this exists for: those
# files would simply be left out of the archive, and the first sign of it
# would be an undefined symbol in something linked much later.
#
# Required: SEPTET_DIR, SEPTET_PREFIX, SEPTET_EXPECT

foreach(var SEPTET_DIR SEPTET_PREFIX SEPTET_EXPECT)
	if(NOT DEFINED ${var})
		message(FATAL_ERROR "SeptetGlobCheck: ${var} not set")
	endif()
endforeach()

file(GLOB produced "${SEPTET_DIR}/${SEPTET_PREFIX}-[0-9][0-9].c")
list(LENGTH produced n)

if(NOT n EQUAL SEPTET_EXPECT)
	message(FATAL_ERROR
		"pepy produced ${n} ${SEPTET_PREFIX}-NN.c files, but this "
		"build expects ${SEPTET_EXPECT}.\n"
		"The ASN.1 module it compiles has gained or lost "
		"definitions. Update the count in the module's "
		"CMakeLists.txt, and the matching OBJS line in its Makefile.")
endif()
