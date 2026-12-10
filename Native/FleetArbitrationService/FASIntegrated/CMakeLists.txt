# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(FASIntegrated ${SRCS})
if(MSVC)
	target_precompile_headers(FASIntegrated
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/FASIntegrated.h>
	)
endif()

if(MSVC)
	set_target_properties (FASIntegrated PROPERTIES FOLDER "FleetArbitrationService" )
endif()

set_target_properties(FASIntegrated
	PROPERTIES
	OUTPUT_NAME FASIntegrated
)

target_include_directories(FASIntegrated
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../SeraSDK>
)

target_link_libraries(FASIntegrated PUBLIC FASBase SeraBase E1Service E1Base B1Base)

if(WIN32)
	target_compile_definitions(FASIntegrated PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
