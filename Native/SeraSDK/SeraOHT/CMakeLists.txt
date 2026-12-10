# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(SeraOHT ${SRCS})
if(MSVC)
	target_precompile_headers(SeraOHT
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/SeraOHT.h>
	)
endif()

if(MSVC)
	set_target_properties (SeraOHT PROPERTIES FOLDER "SeraSDK" )
endif()

set_target_properties(SeraOHT
	PROPERTIES
	OUTPUT_NAME SeraOHT
)

target_include_directories(SeraOHT
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
)

target_link_libraries(SeraOHT PUBLIC SeraBase E1Message E1Base B1Base)

if(WIN32)
	target_compile_definitions(SeraOHT PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
