# quipu/dish/CMakeLists.txt - the DIrectory SHell
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# dish is the DUA: a shell that binds to a DSA and turns typed commands into
# DAP operations. ISODE splits it in two, and the split is worth keeping --
# libdish.a is the twenty-two command implementations, and dish.c is only the
# main loop that reads a line and dispatches to them. Other user agents in
# others/ are the same library behind a different front end, which is why the
# commands are a library rather than more objects in one program.

septet_library(dish
	LINK dsap isode
	NOT_IN_LIBRARY dish.c
	SOURCES
		add.c bind.c compare.c delete.c dishlib.c dishhelp.c edit.c
		filteritem.c fred.c get_ava.c get_filter.c list.c modify.c
		modifyrdn.c move.c read.c search.c showattr.c showentry.c showname.c
		user.c pipe.c)

# ISODE builds xdish and installs a copy named dish; here the target carries
# the installed name, as tsapd and friends do in support/.
add_executable(xdish dish.c)
set_target_properties(xdish PROPERTIES OUTPUT_NAME dish)
target_link_libraries(xdish PRIVATE dish dsap isode m)

# The target is xdish with OUTPUT_NAME dish, so no rename is needed here.
install(TARGETS xdish
	RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

septet_man(dish.1c)
