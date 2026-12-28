# SeptetSubst.cmake - one textual substitution over a generated file
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Run with cmake -P, not included. ISODE post-processes exactly one generated
# header with sed -- acsap/Makefile rewrites decode_ to parse_ in
# OACS-types.h, so the old ACSE's decoders do not collide with the current
# one's -- and sed needs a redirect that add_custom_command cannot give it.
#
# Required: SEPTET_FILE, SEPTET_FROM, SEPTET_TO

foreach(var SEPTET_FILE SEPTET_FROM SEPTET_TO)
	if(NOT DEFINED ${var})
		message(FATAL_ERROR "SeptetSubst: ${var} not set")
	endif()
endforeach()

file(READ "${SEPTET_FILE}" text)
string(REPLACE "${SEPTET_FROM}" "${SEPTET_TO}" text "${text}")
file(WRITE "${SEPTET_FILE}" "${text}")
