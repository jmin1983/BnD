# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(FASBase ${SRCS})
if(MSVC)
	target_precompile_headers(FASBase
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/FASBase.h>
	)
endif()

if(MSVC)
	set_target_properties (FASBase PROPERTIES FOLDER "FleetArbitrationService" )
endif()

set_target_properties(FASBase
	PROPERTIES
	OUTPUT_NAME FASBase
)

target_include_directories(FASBase
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../SeraSDK>
)

target_link_libraries(FASBase PUBLIC SeraBase E1ServiceArbitration E1Service E1Message E1Network E1Base B1Path B1Redic B1Util B1Network B1Base)

if(WIN32)
	target_compile_definitions(FASBase PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
