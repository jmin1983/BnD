# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(SeraEmulation ${SRCS})
if(MSVC)
	target_precompile_headers(SeraEmulation
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/SeraEmulation.h>
	)
endif()

if(MSVC)
	set_target_properties (SeraEmulation PROPERTIES FOLDER "SeraSDK" )
endif()

set_target_properties(SeraEmulation
	PROPERTIES
	OUTPUT_NAME SeraEmulation
)

target_include_directories(SeraEmulation
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../GEMDataSDK>
)

target_link_libraries(SeraEmulation PUBLIC GEMDataOHTStandard SeraBase B1PIO B1SEM B1GEM B1SECS2 B1Network B1Util B1Base)

if(WIN32)
	target_compile_definitions(SeraEmulation PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
