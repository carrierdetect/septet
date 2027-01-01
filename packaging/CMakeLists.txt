# packaging/CMakeLists.txt - how the daemons get started
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# ISODE documented exactly one launcher: lines added by hand to
# /etc/rc.local, in doc/isode-gen.8.md. Nothing in the tree installed them,
# and nothing here did either until now -- which is why CI starts tsapd with a
# bare command line and why nobody noticed.
#
# Three daemons need starting, and only three. tsapd (or iaed in its place)
# execs every responder itself, so iso.ftam, iso.vt, ros.imisc and the rest
# need nothing; the DSA is a static responder that binds its own address, so
# it does; and the FTP gateway was inetd's, so it gets a socket unit.
#
# doc/running.md is the prose version, and the units point at it.

option(SEPTET_WITH_INIT
	"Install service-manager files for this platform" ON)

if(NOT SEPTET_WITH_INIT)
	return()
endif()

# SEPTET_LOGPATH carries a trailing slash, because compat/isofiles.c joins
# paths by sprintf with no separator of its own. mkdir -p does not mind, but a
# unit file reads better without it, and ExecStartPre= splits on whitespace
# rather than tolerating oddities.
string(REGEX REPLACE "/$" "" SEPTET_LOGDIR "${SEPTET_LOGPATH}")

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
	# Not CMAKE_INSTALL_LIBDIR: on Debian and its derivatives
	# GNUInstallDirs makes that lib/<triplet> for a /usr prefix, and
	# systemd does not look there. lib/systemd/system is the path, under
	# whatever prefix is in use -- /usr/local/lib/systemd/system is in
	# systemd's default search path too, which is what makes an install to
	# the default prefix work without a packaging step.
	set(SEPTET_SYSTEMD_UNITDIR "lib/systemd/system" CACHE STRING
		"Where systemd unit files are installed, under the prefix")

	set(units
		septet-tsapd.service
		septet-iaed.service
		septet-quipu.service
		septet-ftpd-ftam@.service)

	foreach(unit IN LISTS units)
		configure_file("systemd/${unit}.in" "${unit}" @ONLY)
		list(APPEND generated_units "${CMAKE_CURRENT_BINARY_DIR}/${unit}")
	endforeach()

	install(FILES ${generated_units}
			"${CMAKE_CURRENT_SOURCE_DIR}/systemd/septet-ftpd-ftam.socket"
		DESTINATION "${SEPTET_SYSTEMD_UNITDIR}")

	# None of them is enabled here. Installing a unit and starting it are
	# different acts: these bind privileged ports and, in the DSA's case,
	# read a tailor file that still names a machine at UCL. A package
	# post-install may enable septet-tsapd; a "cmake --install" must not.
	message(STATUS "  units:      ${CMAKE_INSTALL_PREFIX}/${SEPTET_SYSTEMD_UNITDIR}")
elseif(CMAKE_SYSTEM_NAME MATCHES "BSD|DragonFly")
	# share/examples/rc.d, which is where pkgsrc and the ports tree put
	# rc scripts for the administrator to copy into /etc/rc.d. Installing
	# straight into the boot path is not an installer's call.
	set(SEPTET_RCD_EXAMPLEDIR "${CMAKE_INSTALL_DATAROOTDIR}/examples/rc.d"
		CACHE STRING "Where example rc.d scripts are installed")

	foreach(script septet_tsapd septet_iaed septet_quipu)
		configure_file("rc.d/${script}.in" "${script}" @ONLY)
		list(APPEND generated_scripts
			"${CMAKE_CURRENT_BINARY_DIR}/${script}")
	endforeach()

	install(PROGRAMS ${generated_scripts}
		DESTINATION "${SEPTET_RCD_EXAMPLEDIR}")

	message(STATUS "  rc.d:       ${CMAKE_INSTALL_PREFIX}/${SEPTET_RCD_EXAMPLEDIR}")
else()
	message(STATUS
		"  init:       no service-manager files for ${CMAKE_SYSTEM_NAME}")
endif()

# The prose the units and scripts point at, wherever they were installed.
install(FILES "${PROJECT_SOURCE_DIR}/doc/running.md"
	DESTINATION "${SEPTET_DOCDIR}")
