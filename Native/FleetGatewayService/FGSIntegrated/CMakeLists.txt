# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(FGSIntegrated ${SRCS})
if(MSVC)
	target_precompile_headers(FGSIntegrated
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/FGSIntegrated.h>
	)
endif()

if(MSVC)
	set_target_properties (FGSIntegrated PROPERTIES FOLDER "FleetGatewayService" )
endif()

set_target_properties(FGSIntegrated
	PROPERTIES
	OUTPUT_NAME FGSIntegrated
)

target_include_directories(FGSIntegrated
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../SeraSDK>
)

target_link_libraries(FGSIntegrated PUBLIC FGSOHT FGSAMHS FGSBase SeraBase E1Service E1Base B1Base)

if(WIN32)
	target_compile_definitions(FGSIntegrated PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
