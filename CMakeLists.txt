cmake_minimum_required(VERSION 3.25)
set(VCPKG_TARGET_TRIPLET x64-windows-static-md CACHE STRING "")
project(ItemLock VERSION 0.1.2 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
# Inventory extra-data allocation requires the modern AE layout. No SE/VR claim.
set(ENABLE_SKYRIM_SE OFF CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(COMMONLIBSSE_NG_PATH "" CACHE PATH "Optional existing alandtse CommonLibSSE-NG checkout at the documented revision")
if(COMMONLIBSSE_NG_PATH)
    add_subdirectory("${COMMONLIBSSE_NG_PATH}" CommonLibSSE)
else()
    include(FetchContent)
    FetchContent_Declare(CommonLibSSE_NG
        URL "https://github.com/alandtse/CommonLibSSE-NG/archive/94faaed0c60eddd8347767f2d4d29a97c93bde8c.tar.gz"
        URL_HASH SHA256=168362A41CBCB5EB969E10E933098238DD0639A494B6938EAA1CE251196A7CD0
        DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
    FetchContent_MakeAvailable(CommonLibSSE_NG)
endif()
add_library(ItemLock SHARED src/main.cpp src/ExtraDataListCtor.cpp)
target_precompile_headers(ItemLock PRIVATE src/PCH.h)
target_include_directories(ItemLock PRIVATE extern)
target_link_libraries(ItemLock PRIVATE CommonLibSSE::CommonLibSSE)
target_compile_definitions(ItemLock PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_compile_definitions(ItemLock PRIVATE
    ITEMLOCK_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
    ITEMLOCK_VERSION_MINOR=${PROJECT_VERSION_MINOR}
    ITEMLOCK_VERSION_PATCH=${PROJECT_VERSION_PATCH}
    ITEMLOCK_VERSION_STRING="${PROJECT_VERSION}")
target_compile_options(ItemLock PRIVATE /EHsc /MP /W4 /permissive- /Zc:preprocessor /utf-8 /Zi)
file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}" ITEMLOCK_SOURCE_ROOT)
target_compile_options(ItemLock PRIVATE "/pathmap:${ITEMLOCK_SOURCE_ROOT}=ItemLock")
target_link_options(ItemLock PRIVATE /DEBUG /OPT:REF /OPT:ICF /PDBALTPATH:ItemLock.pdb)
install(TARGETS ItemLock
    RUNTIME DESTINATION SKSE/Plugins COMPONENT Runtime
    LIBRARY DESTINATION SKSE/Plugins COMPONENT Runtime)
install(FILES "$<TARGET_PDB_FILE:ItemLock>" DESTINATION SKSE/Plugins COMPONENT Runtime OPTIONAL)
install(FILES Data/SKSE/Plugins/ItemLock.ini DESTINATION SKSE/Plugins COMPONENT Runtime)
install(FILES README.md CHANGELOG.md SOURCE.txt DESTINATION . COMPONENT Runtime)
install(FILES LICENSE THIRD_PARTY_NOTICES.md DESTINATION . COMPONENT Runtime)
install(DIRECTORY licenses/ DESTINATION licenses COMPONENT Runtime)
add_executable(LockCodecTests tests/LockCodecTests.cpp)
target_include_directories(LockCodecTests PRIVATE src)
enable_testing()
add_test(NAME LockCodecTests COMMAND LockCodecTests)
