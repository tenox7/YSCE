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

# vcpkg provides a CURL config package; macOS/Linux system curl needs the FindCURL module.
find_package(CURL CONFIG QUIET)
if(NOT CURL_FOUND)
	find_package(CURL REQUIRED)
endif()
find_package(nlohmann_json 3.2.0 QUIET CONFIG)
if(NOT nlohmann_json_FOUND)
	find_package(nlohmann_json REQUIRED)
endif()

add_library(${TARGET_NAME} ${SRCS} ${HEADERS})
target_link_libraries(${TARGET_NAME} ${LIB_DEPENDENCY})
target_link_libraries(${TARGET_NAME} ${LIB_DEPENDENCY} CURL::libcurl)
target_link_libraries(${TARGET_NAME} ${LIB_DEPENDENCY} nlohmann_json::nlohmann_json)
target_include_directories(${TARGET_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
