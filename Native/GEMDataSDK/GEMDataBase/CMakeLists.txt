# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(GEMDataBase ${SRCS})
if(MSVC)
	target_precompile_headers(GEMDataBase
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/GEMDataBase.h>
	)
endif()

if(MSVC)
	set_target_properties (GEMDataBase PROPERTIES FOLDER "GEMDataSDK" )
endif()

set_target_properties(GEMDataBase
	PROPERTIES
	OUTPUT_NAME GEMDataBase
)

target_include_directories(GEMDataBase
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
)

target_link_libraries(GEMDataBase PUBLIC B1Base)

if(WIN32)
	target_compile_definitions(GEMDataBase PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
