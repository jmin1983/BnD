# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(OGSIntegrated ${SRCS})
if(MSVC)
	target_precompile_headers(OGSIntegrated
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/OGSIntegrated.h>
	)
endif()

if(MSVC)
	set_target_properties (OGSIntegrated PROPERTIES FOLDER "OnboardGatewayService" )
endif()

set_target_properties(OGSIntegrated
	PROPERTIES
	OUTPUT_NAME OGSIntegrated
)

target_include_directories(OGSIntegrated
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../SeraSDK>
)

target_link_libraries(OGSIntegrated PUBLIC OGSOHT OGSBase SeraBase E1Service E1Base B1Base)

if(WIN32)
	target_compile_definitions(OGSIntegrated PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
