# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(GEMDataOHTStandard ${SRCS})
if(MSVC)
	target_precompile_headers(GEMDataOHTStandard
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/GEMDataOHTStandard.h>
	)
endif()

if(MSVC)
	set_target_properties (GEMDataOHTStandard PROPERTIES FOLDER "GEMDataSDK" )
endif()

set_target_properties(GEMDataOHTStandard
	PROPERTIES
	OUTPUT_NAME GEMDataOHTStandard
)

target_include_directories(GEMDataOHTStandard
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
)

target_link_libraries(GEMDataOHTStandard PUBLIC GEMDataBase B1GEM B1SECS2 B1Network B1Util B1Base)

if(WIN32)
	target_compile_definitions(GEMDataOHTStandard PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
