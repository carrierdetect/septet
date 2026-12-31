# pepy/CMakeLists.txt - the original ASN.1 compiler, posy, and their runtime
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# pepy compiles ASN.1 to C; posy is the same front end emitting type
# declarations instead of encoders. Both are built from one set of objects,
# and both share pepsy's grammar through extract.sh -- note that pepy.h comes
# out of pepsy/pepsy.h.gnrc, not from anything in this directory.
#
# The awkward part is libpepy.a. Its contents are X.208's universal classes
# compiled by pepy itself, and pepy emits one file per definition:
# UPEPY-01.c upwards from UNIV.py, and VPEPY-01.c upwards from the type
# declarations posy derives from the same file. The counts cannot be known
# until the compilers have run, which a makefile can defer and cmake cannot,
# so they are declared here and checked after generation. See
# cmake/SeptetGlobCheck.cmake.

set(UPEPY_COUNT 52)	# definitions in pepsy/UNIV.py
set(VPEPY_COUNT 35)	# definitions in the UNIV-types.py posy derives from it

# ---------------------------------------------------------------------------
# The compilers' own sources
# ---------------------------------------------------------------------------

septet_extract(pepy.h INPUT "${PROJECT_SOURCE_DIR}/pepsy/pepsy.h.gnrc"
	MARKERS PEPY)
septet_extract(yacc.y INPUT yacc.y.gnrc MARKERS PEPY)
septet_extract(lex.l  INPUT lex.l.gnrc  MARKERS PEPY)

# Expect 20 shift/reduce and 9 reduce/reduce conflicts, as ISODE's Makefile
# says and bison still reports. See the note in pepsy/CMakeLists.txt.
septet_yacc(yacc.c yacc.y)
septet_lex(lex.c lex.l)

# yacc.c does "#include \"lex.c\"", so the dependency has to be declared.
set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/yacc.c"
	PROPERTIES OBJECT_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lex.c")

# One version stamp serves both compilers, as in ISODE: pepyvrsn.o is linked
# into xpepy and xposy alike, so "posy -v" reports pepy's version. Kept that
# way rather than tidied, because the two really are one program.
septet_version_stamp(pepy stamp
	pepy.c pepy_do.c pepy_undo.c pepy_misc.c posy.c)

add_library(pepy_front OBJECT
	pepy_misc.c
	"${CMAKE_CURRENT_BINARY_DIR}/yacc.c"
	"${CMAKE_CURRENT_BINARY_DIR}/pepy.h"
	"${stamp}")
target_include_directories(pepy_front PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_definitions(pepy_front PRIVATE
	"PEPYPATH=\".:${SEPTET_PEPYDIRM}\"")
target_link_libraries(pepy_front PRIVATE septet_common)

add_executable(xpepy pepy.c pepy_do.c pepy_undo.c
	$<TARGET_OBJECTS:pepy_front>)
add_executable(xposy posy.c $<TARGET_OBJECTS:pepy_front>)

foreach(tool xpepy xposy)
	target_include_directories(${tool} PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
	target_compile_definitions(${tool} PRIVATE
		"PEPYPATH=\".:${SEPTET_PEPYDIRM}\"")
	# ISODE links a hand-picked set of psap and compat objects here, to
	# keep the tool small; linking the archives reaches the same place and
	# leaves one object list to maintain instead of two.
	target_link_libraries(${tool} PRIVATE psap compat m)
	add_dependencies(${tool} pepy_front)
endforeach()

# posy.c includes pepy.h, which pepy_front's source list is what causes to be
# generated. xposy does not compile anything of pepy_front's own, so say it.
add_dependencies(xposy pepy_front)

# ---------------------------------------------------------------------------
# The runtime library
# ---------------------------------------------------------------------------
#
# Inputs are copied into the build directory and named relatively, because
# pepy and posy write the path they are given into the generated code. See
# the longer note in pepsy/CMakeLists.txt.

configure_file("${PROJECT_SOURCE_DIR}/pepsy/UNIV.py" UNIV.py COPYONLY)

# posy derives the type declarations from the same ASN.1 module pepy compiles.
add_custom_command(
	OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/UNIV-types.py"
	       "${CMAKE_CURRENT_BINARY_DIR}/UNIV-types.h"
	COMMAND xposy -f -h -m -o UNIV-types.py UNIV.py
	WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
	DEPENDS xposy "${CMAKE_CURRENT_BINARY_DIR}/UNIV.py"
	COMMENT "xposy UNIV.py"
	VERBATIM)

# The two generators write a UNIV.ph apiece into this directory, so they are
# sequenced rather than left to race: the UPEPY pass waits for the posy pass
# above. Nothing consumes UNIV.ph during the build -- it is an installed
# artefact -- so neither declares it as an output.
set(upepy_sources "")
foreach(i RANGE 1 ${UPEPY_COUNT})
	string(REGEX REPLACE "^([0-9])$" "0\\1" n "${i}")
	list(APPEND upepy_sources "${CMAKE_CURRENT_BINARY_DIR}/UPEPY-${n}.c")
endforeach()

add_custom_command(
	OUTPUT ${upepy_sources}
	COMMAND xpepy -a PY_advise -m -A -b UPEPY UNIV.py
	COMMAND "${CMAKE_COMMAND}"
		"-DSEPTET_DIR=${CMAKE_CURRENT_BINARY_DIR}"
		-DSEPTET_PREFIX=UPEPY
		-DSEPTET_EXPECT=${UPEPY_COUNT}
		-P "${PROJECT_SOURCE_DIR}/cmake/SeptetGlobCheck.cmake"
	WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
	DEPENDS xpepy "${CMAKE_CURRENT_BINARY_DIR}/UNIV.py"
		"${CMAKE_CURRENT_BINARY_DIR}/UNIV-types.py"
		"${PROJECT_SOURCE_DIR}/cmake/SeptetGlobCheck.cmake"
	COMMENT "xpepy UNIV.py -> ${UPEPY_COUNT} UPEPY files"
	VERBATIM)

set(vpepy_sources "")
foreach(i RANGE 1 ${VPEPY_COUNT})
	string(REGEX REPLACE "^([0-9])$" "0\\1" n "${i}")
	list(APPEND vpepy_sources "${CMAKE_CURRENT_BINARY_DIR}/VPEPY-${n}.c")
endforeach()

add_custom_command(
	OUTPUT ${vpepy_sources}
	COMMAND xpepy -a PY_advise -m -b VPEPY UNIV-types.py
	COMMAND "${CMAKE_COMMAND}"
		"-DSEPTET_DIR=${CMAKE_CURRENT_BINARY_DIR}"
		-DSEPTET_PREFIX=VPEPY
		-DSEPTET_EXPECT=${VPEPY_COUNT}
		-P "${PROJECT_SOURCE_DIR}/cmake/SeptetGlobCheck.cmake"
	WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
	DEPENDS xpepy "${CMAKE_CURRENT_BINARY_DIR}/UNIV-types.py"
		${upepy_sources}
		"${PROJECT_SOURCE_DIR}/cmake/SeptetGlobCheck.cmake"
	COMMENT "xpepy UNIV-types.py -> ${VPEPY_COUNT} VPEPY files"
	VERBATIM)

# septet_pepy_compile(<stem>) - ISODE's ".py.c" suffix rule, one file at a
# time. The input is copied in first for the same path reason as above.
function(septet_pepy_compile stem)
	configure_file(${stem}.py ${stem}.py COPYONLY)
	add_custom_command(
		OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${stem}.c"
		COMMAND xpepy -a PY_advise -m ${stem}.py
		WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
		DEPENDS xpepy "${CMAKE_CURRENT_BINARY_DIR}/${stem}.py"
		COMMENT "xpepy ${stem}.py"
		VERBATIM)
endfunction()

septet_pepy_compile(testdebug)

septet_library(pepy
	NO_STAMP
	LINK pepsy psap compat
	SOURCES
		py_pp.c
		"${CMAKE_CURRENT_BINARY_DIR}/testdebug.c"
		${upepy_sources}
		${vpepy_sources})

target_compile_definitions(pepy PRIVATE
	"PEPYPATH=\".:${SEPTET_PEPYDIRM}\"")

# PRIVATE, unlike pepsy's: this UNIV-types.h is posy's rendering of the same
# ASN.1 module and a different file with the same name. ISODE keeps it out of
# h/ for that reason, and anything outside this directory that wants it names
# it "../pepy/UNIV-types.h" -- see the path posy itself writes into generated
# code in posy.c.
target_include_directories(pepy PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")

# ---------------------------------------------------------------------------
# The two test drivers ISODE's "all" builds
# ---------------------------------------------------------------------------

foreach(prog pepytest pp)
	septet_pepy_compile(${prog})
	add_executable(${prog} "${CMAKE_CURRENT_BINARY_DIR}/${prog}.c")
	target_include_directories(${prog} PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
	target_link_libraries(${prog} PRIVATE pepy pepsy psap compat m)
endforeach()

# pepytest and pp are test drivers and are not installed, as in ISODE.
install(PROGRAMS "$<TARGET_FILE:xpepy>"
	DESTINATION "${CMAKE_INSTALL_BINDIR}" RENAME pepy)
install(PROGRAMS "$<TARGET_FILE:xposy>"
	DESTINATION "${CMAKE_INSTALL_BINDIR}" RENAME posy)
