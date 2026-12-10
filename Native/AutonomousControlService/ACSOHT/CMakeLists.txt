# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(ACSOHT ${SRCS})
if(MSVC)
	target_precompile_headers(ACSOHT
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/ACSOHT.h>
	)
endif()

if(MSVC)
	set_target_properties (ACSOHT PROPERTIES FOLDER "AutonomousControlService" )
endif()

set_target_properties(ACSOHT
	PROPERTIES
	OUTPUT_NAME ACSOHT
)

target_include_directories(ACSOHT
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../SeraSDK>
)

target_link_libraries(ACSOHT PUBLIC ACSBase SeraOHT SeraBase E1ServiceArbitration E1Service E1Message E1Network E1Base B1PIO B1Path B1Redic B1Util B1Network B1Base)

if(WIN32)
	target_compile_definitions(ACSOHT PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
