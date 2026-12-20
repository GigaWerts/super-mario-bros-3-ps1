cmake_minimum_required(VERSION 3.21)

project(
	smb3ps1
	LANGUAGES    CXX
	VERSION      1.0.0
	DESCRIPTION  "Super Mario Bros. 3 clone - PlayStation 1 port (personal study project)"
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

file(GLOB _sources CONFIGURE_DEPENDS
	${PROJECT_SOURCE_DIR}/src/*.cpp
	${PROJECT_SOURCE_DIR}/src/compat/*.cpp
)

psn00bsdk_add_executable(smb3ps1 GPREL ${_sources})

target_include_directories(smb3ps1 PRIVATE
	${PROJECT_SOURCE_DIR}/src
	${PROJECT_SOURCE_DIR}/src/compat
)

target_compile_options(smb3ps1 PRIVATE
	-Wno-write-strings
	-Wno-narrowing
	-Wno-unused-variable
	-Wno-unused-but-set-variable
	-Wno-unused-function
	-Wno-format
	-Wno-pointer-arith
	-Wno-register
	-fpermissive
)

psn00bsdk_add_cd_image(
	smb3iso
	smb3ps1
	${PROJECT_SOURCE_DIR}/iso/iso.xml
	DEPENDS smb3ps1 ${PROJECT_SOURCE_DIR}/build/assets.bin
)
