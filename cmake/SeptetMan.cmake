# SeptetMan.cmake - install ISODE's manual pages where man will find them
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# ISODE's pages carry the section suffixes of 1980s BSD: ftam.1c, vtd.8c,
# libtsap.3n -- 1c for a command that talks to a network, 8c for the daemon
# behind it, 3n for the library they share. Nothing in tier 1 looks in man1c:
# man-db and mandoc both search man<digit> only, so the letter is dropped here
# and the page keeps its stem. ISODE dropped it too, in util/inst-man.sh,
# which is why that script took a -bsd42 flag; the script is not in the tree.
#
# The stem and not the installed program name. ftam2/ftamd.8c is ".TH FTAMD
# 8C" and documents a responder whose own synopsis calls it iso.ftam, because
# iso.ftam is the name isod execs it under; "man ftamd" is what the manual set
# tells the reader to type and what the other pages cross-reference. Renaming
# the page to match the binary would break every one of those references.

include_guard(GLOBAL)

# septet_man(<page>...)
#
# Each page is a file in the current source directory whose name ends in a
# manual section, optionally followed by one BSD letter.
function(septet_man)
	foreach(page IN LISTS ARGN)
		if(NOT page MATCHES "^(.+)\\.([0-9])[a-z]?$")
			message(FATAL_ERROR
				"septet_man: ${page} does not end in a "
				"manual section")
		endif()

		install(FILES "${page}"
			DESTINATION
				"${CMAKE_INSTALL_MANDIR}/man${CMAKE_MATCH_2}"
			RENAME "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}")
	endforeach()
endfunction()
