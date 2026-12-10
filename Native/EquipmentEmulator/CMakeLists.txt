# Sources
file(GLOB SRCS_G "*.cpp")
MACRO_SOURCES_AUTO(SRCS ${SRCS_G})

# Headers
file(GLOB HDRS_G "*.h")
MACRO_HEADERS_AUTO(SRCS ${HDRS_G})

add_executable(EquipmentEmulator ${SRCS})
if(MSVC)
	target_precompile_headers(EquipmentEmulator
	PRIVATE
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/pch.h>
	)
endif()

if(MSVC)
	set_target_properties(EquipmentEmulator PROPERTIES FOLDER "app" )
endif()

target_include_directories(EquipmentEmulator
	PRIVATE
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../B1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../E1>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../SeraSDK>
)

target_link_libraries(EquipmentEmulator PRIVATE SeraEmulation SeraOHT SeraBase E1Service E1Message E1Network E1Base B1PIO B1Redic B1Util B1Network B1Base)

if(WIN32)
	target_compile_definitions(EquipmentEmulator PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
