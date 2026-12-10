# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(FGSOHT ${SRCS})
if(MSVC)
	target_precompile_headers(FGSOHT
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/FGSOHT.h>
	)
endif()

if(MSVC)
	set_target_properties (FGSOHT PROPERTIES FOLDER "FleetGatewayService" )
endif()

set_target_properties(FGSOHT
	PROPERTIES
	OUTPUT_NAME FGSOHT
)

target_include_directories(FGSOHT
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../GEMDataSDK>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../SeraSDK>
)

target_link_libraries(FGSOHT PUBLIC FGSAMHS FGSBase GEMDataOHTStandard SeraOHT SeraBase E1ServiceGateway E1Service E1Message E1Network E1Base B1SEM B1GEM B1SECS2 B1Redic B1Util B1Network B1Base)

if(WIN32)
	target_compile_definitions(FGSOHT PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
