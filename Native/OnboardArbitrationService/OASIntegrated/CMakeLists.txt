# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_library(OASIntegrated ${SRCS})
if(MSVC)
	target_precompile_headers(OASIntegrated
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/OASIntegrated.h>
	)
endif()

if(MSVC)
	set_target_properties (OASIntegrated PROPERTIES FOLDER "OnboardArbitrationService" )
endif()

set_target_properties(OASIntegrated
	PROPERTIES
	OUTPUT_NAME OASIntegrated
)

target_include_directories(OASIntegrated
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../SeraSDK>
)

target_link_libraries(OASIntegrated PUBLIC OASBase SeraBase E1Service E1Base B1Base)

if(WIN32)
	target_compile_definitions(OASIntegrated PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
