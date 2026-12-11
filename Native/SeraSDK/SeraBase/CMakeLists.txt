# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(SeraBase ${SRCS})
if(MSVC)
	target_precompile_headers(SeraBase
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/SeraBase.h>
	)
endif()

if(MSVC)
	set_target_properties (SeraBase PROPERTIES FOLDER "SeraSDK" )
endif()

set_target_properties(SeraBase
	PROPERTIES
	OUTPUT_NAME SeraBase
)

target_include_directories(SeraBase
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
)

target_link_libraries(SeraBase PUBLIC E1Message E1Base B1Path B1Base)

if(WIN32)
	target_compile_definitions(SeraBase PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
