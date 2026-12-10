# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(ACSIntegrated ${SRCS})
if(MSVC)
	target_precompile_headers(ACSIntegrated
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/ACSIntegrated.h>
	)
endif()

if(MSVC)
	set_target_properties (ACSIntegrated PROPERTIES FOLDER "AutonomousControlService" )
endif()

set_target_properties(ACSIntegrated
	PROPERTIES
	OUTPUT_NAME ACSIntegrated
)

target_include_directories(ACSIntegrated
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../SeraSDK>
)

target_link_libraries(ACSIntegrated PUBLIC ACSOHT ACSBase SeraBase E1Service E1Base B1Base)

if(WIN32)
	target_compile_definitions(ACSIntegrated PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
