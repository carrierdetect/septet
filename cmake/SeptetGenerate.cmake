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

# septet_rosy(<BASE> INPUT <interface.ry> MODULE <module.py>)
#
# Runs xrosy over a remote operations interface, producing the ASN.1 module
# named by MODULE plus <BASE>-ops.c, <BASE>-ops.h and <BASE>-stubs.c. BASE is
# the interface's own name as declared inside the file. The ASN.1 it writes is
# then fed to septet_pepsy, so the two run in that order.
function(septet_rosy base)
	cmake_parse_arguments(ARG "" "INPUT;MODULE" "" ${ARGN})

	if(NOT ARG_INPUT OR NOT ARG_MODULE)
		message(FATAL_ERROR
			"septet_rosy(${base}): INPUT and MODULE are both "
			"required")
	endif()

	get_filename_component(stem "${ARG_INPUT}" NAME)
	configure_file("${ARG_INPUT}" "${stem}" COPYONLY)

	add_custom_command(
		OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${ARG_MODULE}"
		       "${CMAKE_CURRENT_BINARY_DIR}/${base}-ops.c"
		       "${CMAKE_CURRENT_BINARY_DIR}/${base}-ops.h"
		       "${CMAKE_CURRENT_BINARY_DIR}/${base}-stubs.c"
		COMMAND xrosy -m -pepsy -o "${ARG_MODULE}" "${stem}"
		WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
		DEPENDS xrosy "${CMAKE_CURRENT_BINARY_DIR}/${stem}"
		COMMENT "xrosy ${stem}"
		VERBATIM)
endfunction()

# septet_pepsy(<BASE> INPUT <module.py> [SUBST <from> <to>])
#
# Runs xpepsy over one ASN.1 module, producing <BASE>_tables.c and
# <BASE>-types.h. BASE is the name of the ASN.1 module inside the file, not
# the file's own name -- ps.py holds module PS -- so it has to be given.
#
# SUBST applies one textual replacement to the generated header afterwards.
# Only acsap needs it, and only for OACS-types.h; see cmake/SeptetSubst.cmake.
#
# FLAGS overrides the compiler flags, which default to what every module above
# psap wants. dsap/x500as passes a different set: ISODE's Makefile there omits
# -f and -h, and the generated encoders differ accordingly, so the flags are
# per-module rather than a property of the compiler.
#
# INCLUDE names a header for xpepsy to #include at the top of what it writes
# (its -i). The X.500 modules use it for their hand-written -cdefs.h, which
# declare the structs the embedded C actions assign to.
#
# EXTRA_DEPENDS adds order-only inputs: a .ph file another module produced, or
# one copied in beside the input.
#
# The input is copied into the build directory and named relatively, because
# xpepsy writes the path it is given into the "# line" markers of what it
# generates. See the longer note in pepsy/CMakeLists.txt.
function(septet_pepsy base)
	cmake_parse_arguments(ARG "" "INPUT;INCLUDE"
		"SUBST;FLAGS;EXTRA_DEPENDS" ${ARGN})

	if(NOT ARG_INPUT)
		message(FATAL_ERROR "septet_pepsy(${base}): INPUT is required")
	endif()
	if(ARG_UNPARSED_ARGUMENTS)
		message(FATAL_ERROR
			"septet_pepsy(${base}): unrecognised "
			"'${ARG_UNPARSED_ARGUMENTS}'")
	endif()

	if(NOT ARG_FLAGS)
		set(ARG_FLAGS -A -f -h -m)
	endif()
	set(iflag "")
	if(ARG_INCLUDE)
		set(iflag -i "${ARG_INCLUDE}")
	endif()

	get_filename_component(stem "${ARG_INPUT}" NAME)
	# An input already in the build directory is one another generator has
	# just written -- imisc's ASN.1 comes out of xrosy -- so there is
	# nothing to copy and nothing to copy it from at configure time.
	if(NOT ARG_INPUT STREQUAL "${CMAKE_CURRENT_BINARY_DIR}/${stem}")
		configure_file("${ARG_INPUT}" "${stem}" COPYONLY)
	endif()

	set(tables "${CMAKE_CURRENT_BINARY_DIR}/${base}_tables.c")
	set(types  "${CMAKE_CURRENT_BINARY_DIR}/${base}-types.h")

	set(post "")
	if(ARG_SUBST)
		list(LENGTH ARG_SUBST n)
		if(NOT n EQUAL 2)
			message(FATAL_ERROR
				"septet_pepsy(${base}): SUBST takes exactly "
				"two arguments, from and to")
		endif()
		list(GET ARG_SUBST 0 from)
		list(GET ARG_SUBST 1 to)
		set(post COMMAND "${CMAKE_COMMAND}"
			"-DSEPTET_FILE=${types}"
			"-DSEPTET_FROM=${from}"
			"-DSEPTET_TO=${to}"
			-P "${PROJECT_SOURCE_DIR}/cmake/SeptetSubst.cmake")
	endif()

	add_custom_command(
		OUTPUT "${tables}" "${types}"
		COMMAND xpepsy ${iflag} ${ARG_FLAGS} "${stem}"
		${post}
		WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
		DEPENDS xpepsy "${CMAKE_CURRENT_BINARY_DIR}/${stem}"
			${ARG_EXTRA_DEPENDS}
		COMMENT "xpepsy ${stem}"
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

# septet_pepy_compile(<stem> [OUTPUT <name.c>])
#
# ISODE's ".py.c" suffix rule, one file at a time: xpepy rather than xpepsy,
# which emits encode and decode functions where pepsy emits tables. The input
# is copied into the binary directory first, as the pepsy rule does, because
# xpepy writes its output beside its input and the source tree is not the
# place for it.
#
# OUTPUT exists for vt/, which does not take the suffix rule's name. Its
# Makefile spells every one of its ten modules out with -o:
#
#     BK_CONTENT.c: bk_content.py $(TOPDIR)pepy/xpepy
#             $(TOPDIR)pepy/xpepy -a PY_advise -m $(PYFLAGS) -o $@ bk_content.py
#
# so bk_content.py becomes BK_CONTENT.c. Without OUTPUT the stem's own name is
# used, which is what pepy/ wants for testdebug.py.
#
# $(PYFLAGS) is in that command line and in five of dsap/x500as's, and no
# config defines it, so it has always expanded to nothing. See issue #7.
function(septet_pepy_compile stem)
	cmake_parse_arguments(ARG "" "OUTPUT" "" ${ARGN})
	if(ARG_UNPARSED_ARGUMENTS)
		message(FATAL_ERROR
			"septet_pepy_compile(${stem}): unrecognised "
			"'${ARG_UNPARSED_ARGUMENTS}'")
	endif()
	if(NOT ARG_OUTPUT)
		set(ARG_OUTPUT "${stem}.c")
	endif()

	configure_file(${stem}.py ${stem}.py COPYONLY)
	add_custom_command(
		OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${ARG_OUTPUT}"
		COMMAND xpepy -a PY_advise -m -o "${ARG_OUTPUT}" ${stem}.py
		WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
		DEPENDS xpepy "${CMAKE_CURRENT_BINARY_DIR}/${stem}.py"
		COMMENT "xpepy ${stem}.py"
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
