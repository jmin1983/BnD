# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_executable(FleetArbitrationService ${SRCS})
if(MSVC)
	set_target_properties(FleetArbitrationService PROPERTIES FOLDER "app" )
endif()

target_include_directories(FleetArbitrationService
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../SeraSDK>
)

target_link_libraries(FleetArbitrationService PRIVATE FASIntegrated)

if(WIN32)
	target_compile_definitions(FleetArbitrationService PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
