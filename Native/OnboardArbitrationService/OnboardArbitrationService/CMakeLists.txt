# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_executable(OnboardArbitrationService ${SRCS})
if(MSVC)
	set_target_properties(OnboardArbitrationService PROPERTIES FOLDER "app" )
endif()

target_include_directories(OnboardArbitrationService
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../SeraSDK>
)

target_link_libraries(OnboardArbitrationService PRIVATE OASIntegrated)

if(WIN32)
	target_compile_definitions(OnboardArbitrationService PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
