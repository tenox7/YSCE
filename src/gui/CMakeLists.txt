set(TARGET_NAME ysflight_gui)
set(LIB_DEPENDENCY ysflight_ui ysjoystick)

set(CURL_DIR "")


set(SRCS
fsmenu.cpp
fsmenu_file.cpp
fsmenu_net.cpp
fsmenu_sim.cpp
fsmenu_util.cpp
fsmenu_option.cpp
fsguicommondialog.cpp
fsguinetdialog.cpp
fsguimaincanvas.cpp
fsguisiminfodialog.cpp
)

set(HEADERS
fsmenu.h
fsguicommondialog.h
fsguinetdialog.h
fsguimaincanvas.h
fsguisiminfodialog.h
)

add_library(${TARGET_NAME} ${SRCS} ${HEADERS})
target_link_libraries(${TARGET_NAME} ${LIB_DEPENDENCY})
if(RISCOS)
	set(YS_NO_SERVER_LIST ON)
endif()
if(YS_NO_SERVER_LIST)
	# Without curl and nlohmann-json (RISC OS for now, or -DYS_NO_SERVER_LIST=ON)
	# the server list download is compiled out and the host is typed in by hand.
	target_compile_definitions(${TARGET_NAME} PRIVATE YS_NO_SERVER_LIST)
else()
	# Module mode works for system curl and for vcpkg (which wraps FindCURL).
	find_package(CURL REQUIRED)
	find_package(nlohmann_json 3.2.0 QUIET CONFIG)
	if(NOT nlohmann_json_FOUND)
		find_package(nlohmann_json REQUIRED)
	endif()
	target_link_libraries(${TARGET_NAME} ${LIB_DEPENDENCY} CURL::libcurl)
	target_link_libraries(${TARGET_NAME} ${LIB_DEPENDENCY} nlohmann_json::nlohmann_json)
endif()
target_include_directories(${TARGET_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
