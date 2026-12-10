# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_executable(HostEmulator ${SRCS})
if(MSVC)
	target_precompile_headers(HostEmulator
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/pch.h>
	)
endif()

if(MSVC)
	set_target_properties(HostEmulator PROPERTIES FOLDER "app" )
endif()

target_include_directories(HostEmulator
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../SeraSDK>
)

target_link_libraries(HostEmulator PRIVATE SeraEmulation SeraBase B1SEM B1GEM B1SECS2 B1Network B1Util B1Base)

if(WIN32)
	target_compile_definitions(HostEmulator PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
