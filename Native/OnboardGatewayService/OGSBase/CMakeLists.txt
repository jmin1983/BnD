# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(OGSBase ${SRCS})
if(MSVC)
	target_precompile_headers(OGSBase
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/OGSBase.h>
	)
endif()

if(MSVC)
	set_target_properties (OGSBase PROPERTIES FOLDER "OnboardGatewayService" )
endif()

set_target_properties(OGSBase
	PROPERTIES
	OUTPUT_NAME OGSBase
)

target_include_directories(OGSBase
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../SeraSDK>
)

target_link_libraries(OGSBase PUBLIC SeraBase E1ServiceGateway E1Service E1Message E1Network E1Base B1Redic B1Util B1Network B1Base)

if(WIN32)
	target_compile_definitions(OGSBase PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
