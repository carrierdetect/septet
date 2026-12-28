# SeptetLibrary.cmake - the shape every ISODE module library has
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# ISODE's modules are uniform: a list of sources, a generated version stamp
# compiled in beside them, and a static archive named after the module. The
# function below is that shape, so a module's CMakeLists.txt is its source
# list and nothing else -- which is the point, because phase 5's object-list
# generator reads those lists back out to keep the legacy makefiles in step.

include_guard(GLOBAL)

# septet_version_stamp(<module> <out-var> [source...])
#
# Adds the rule producing <module>vrsn.c and returns its path. The sources are
# the rule's dependencies, mirroring ISODE's own "<module>vrsn.c: $(OFILES)":
# the stamp is refreshed when the module is actually rebuilt, and not on every
# build, which would relink the world each time.
function(septet_version_stamp module out)
	set(stampdir "${CMAKE_CURRENT_BINARY_DIR}/stamp")
	set(stampsrc "${stampdir}/${module}vrsn.c")

	add_custom_command(
		OUTPUT "${stampsrc}"
		COMMAND "${CMAKE_COMMAND}"
			"-DSEPTET_MODULE=${module}"
			"-DSEPTET_VERSION_SH=${PROJECT_SOURCE_DIR}/util/version.sh"
			"-DSEPTET_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
			"-DSEPTET_STAMP_DIR=${stampdir}"
			"-DSEPTET_OUTPUT=${stampsrc}"
			-P "${PROJECT_SOURCE_DIR}/cmake/SeptetVersionStamp.cmake"
		DEPENDS ${ARGN} "${PROJECT_SOURCE_DIR}/util/version.sh"
		COMMENT "Stamping ${module}"
		VERBATIM)

	set(${out} "${stampsrc}" PARENT_SCOPE)
endfunction()

# septet_library(<module> SOURCES <source>... [LINK <target>...] [NO_STAMP])
#
# The target is named for the module, so cmake produces lib<module>.a exactly
# as make-lib.sh does. LINK names other Septet libraries this one needs at
# link time; ISODE's makefiles spell that as LIBES.
#
# NO_STAMP leaves the version stamp out. Most libraries carry their own, but
# pepsy and pepy put theirs in the compiler they build instead of in the
# library beside it, and the stamp has to go where the original build put it
# or "pepsy -v" loses its version.
function(septet_library module)
	cmake_parse_arguments(ARG "NO_STAMP" "" "SOURCES;LINK" ${ARGN})

	if(NOT ARG_SOURCES)
		message(FATAL_ERROR "septet_library(${module}): no SOURCES")
	endif()
	if(ARG_UNPARSED_ARGUMENTS)
		message(FATAL_ERROR
			"septet_library(${module}): unrecognised "
			"'${ARG_UNPARSED_ARGUMENTS}'")
	endif()

	if(ARG_NO_STAMP)
		set(stamp "")
	else()
		septet_version_stamp(${module} stamp ${ARG_SOURCES})
	endif()

	add_library(${module} STATIC ${ARG_SOURCES} ${stamp})
	target_link_libraries(${module} PUBLIC septet_common ${ARG_LINK})

	# -I. and -I<build>, matching config/linux.make's OPTIONS. The module's
	# own directory carries its private headers, and its build directory
	# carries the ones the ASN.1 compilers will generate there.
	target_include_directories(${module} PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}"
		"${CMAKE_CURRENT_BINARY_DIR}")
endfunction()
