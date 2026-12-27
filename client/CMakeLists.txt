cmake_minimum_required(VERSION 3.21)

if (${CMAKE_SOURCE_DIR} STREQUAL ${CMAKE_BINARY_DIR})
    message(FATAL_ERROR
        "In-source builds not allowed.
        Please make a new directory (called a build directory) and run CMake from there.
        You may need to remove CMakeCache.txt."
    )
endif()

project(wowdecomp CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Opcão para habilitar testes
option(ENABLE_TESTS "Build unit tests" OFF)

# AddressSanitizer opcional (MSVC): detecta use-after-free, buffer overflow, etc.
# Uso: cmake ... -DENABLE_ASAN=ON  (apenas x64, Debug/RelWithDebInfo)
option(ENABLE_ASAN "Enable AddressSanitizer (MSVC x64)" OFF)

# Build completo (WowClient/render/rede) segue Windows-only. Fora do Windows o
# configure so completa no subconjunto portavel (padrao ON em nao-Windows);
# -DWOWDECOMP_PORTABLE_LIBS_ONLY=OFF em nao-Windows e erro explicito, nao trava generica.
if (NOT WIN32)
    set(_WOWDECOMP_PORTABLE_DEFAULT ON)
else ()
    set(_WOWDECOMP_PORTABLE_DEFAULT OFF)
endif ()
option(WOWDECOMP_PORTABLE_LIBS_ONLY
    "Build only portable libraries (required on non-Windows; WowClient target is Windows-only)"
    ${_WOWDECOMP_PORTABLE_DEFAULT})
unset(_WOWDECOMP_PORTABLE_DEFAULT)
if (NOT WIN32 AND NOT WOWDECOMP_PORTABLE_LIBS_ONLY)
    message(FATAL_ERROR
        "Full wowdecomp build (WowClient executable) is Windows-only. "
        "On this platform reconfigure with -DWOWDECOMP_PORTABLE_LIBS_ONLY=ON "
        "to build the portable library subset (currently: jpeg).")
endif ()
if (WOWDECOMP_PORTABLE_LIBS_ONLY)
    message(STATUS "WOWDECOMP_PORTABLE_LIBS_ONLY: building portable library subset only; WowClient target excluded.")
endif ()

# x64 is the target. Win32 stays buildable: it is the configuration whose struct layouts can be
# checked against Wow.exe 3.3.5a (12340).
if (CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(WOWDECOMP_ARCH_64 1)
    add_compile_definitions(WOWDECOMP_ARCH_64=1)
elseif (CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(WOWDECOMP_ARCH_32 1)
    add_compile_definitions(WOWDECOMP_ARCH_32=1)
    # x87 floating point like the VS2005 original; keeps Win32 code comparable with the binary (re/tools/verify.py).
    if (MSVC)
        add_compile_options(/arch:IA32 /fp:fast)
    endif ()
    # 32-bit time_t like the original build: time/localtime/mktime resolve to _time32/_localtime32/_mktime32.
    add_compile_definitions(_USE_32BIT_TIME_T)
else ()
    message(FATAL_ERROR "Unsupported pointer size.")
endif ()

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_compile_definitions(NOMINMAX)
if (WIN32)
    add_compile_definitions(
        WIN32
        _WINDOWS
        WIN32_LEAN_AND_MEAN
        _CRT_SECURE_NO_WARNINGS
    )
endif ()

# Off by default: the client checks MPQ file MD5s (signaturefile) and GlueXML/FrameXML/AddOn .toc.sig files like the
# original. ON accepts unsigned or modified game data and interface files.
option(WOWDECOMP_DISABLE_SIGNATURE_CHECKS "Skip MPQ file signature and .toc signature checks" OFF)
if (WOWDECOMP_DISABLE_SIGNATURE_CHECKS)
    add_compile_definitions(DISABLE_SIGNATURE_CHECKS=1)
endif ()

# Game identity (build 12340, version 3.3.5, client name) lives in GameVersion.h at the repository root.
# WaystoneVersion.h is regenerated from git on every build; the login screen shows its build number.
set(WAYSTONE_VERSION_HEADER ${CMAKE_BINARY_DIR}/generated/WaystoneVersion.h)
add_custom_target(WaystoneVersion
    COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_SOURCE_DIR} -DOUTPUT=${WAYSTONE_VERSION_HEADER} -P ${CMAKE_SOURCE_DIR}/cmake/GenerateWaystoneVersion.cmake
    BYPRODUCTS ${WAYSTONE_VERSION_HEADER}
    VERBATIM
)
include_directories(${CMAKE_BINARY_DIR}/generated)

# Third-party code is linked, not decompiled, for now.
# Fora do subconjunto portavel: as libs de ThirdParty nao sao necessarias as libs portaveis.
if (NOT WOWDECOMP_PORTABLE_LIBS_ONLY AND EXISTS ${CMAKE_SOURCE_DIR}/ThirdParty/CMakeLists.txt)
    add_subdirectory(ThirdParty)
endif ()

# Cobertura MSVC (job SonarQube do CI): opcoes de diretorio, herdadas por
# todos os subdiretorios adicionados abaixo (incl. Tests). Nao usar foreach
# sobre get_cmake_property(TARGETS): no diretorio raiz ela retorna NOTFOUND
# (targets de subdiretorios nao sao listados) e target_compile_options
# aborta o configure com "target NOTFOUND".
if (MSVC AND CMAKE_BUILD_TYPE STREQUAL "Coverage")
    add_compile_options(/Od /Zi)
    add_link_options(/DEBUG:FULL /PROFILE)
endif ()

# AddressSanitizer opcional (código proprio). ThirdParty foi adicionado antes
# desta diretiva, portanto nao herda o /fsanitize (libs antigas nao sao ASan-clean).
if (MSVC AND ENABLE_ASAN)
    if (NOT WOWDECOMP_ARCH_64)
        message(FATAL_ERROR "ENABLE_ASAN requer build x64 (MSVC).")
    endif ()
    add_compile_options(/fsanitize=address)
    add_link_options(/INFERASANLIBS)
    add_compile_definitions(_DISABLE_VECTOR_ANNOTATION _DISABLE_STRING_ANNOTATION)
endif ()

# Politica de warnings para o codigo proprio. ThirdParty foi adicionado acima e
# nao herda estas opcoes. /WX fica desligado: a base decompilada ainda tem avisos
# conhecidos (enums unsigned, conversoes) que serao tratados em lotes.
if (MSVC)
    add_compile_options(/W4)
else ()
    # -Wno-register: C legado de terceiros (jpeg) e compilado como C++ (LANGUAGE CXX)
    # e usa `register`, invalido em C++17 no Clang (GCC aceita como extensao).
    add_compile_options(-Wall -Wextra -Wno-register)
endif ()

if (WOWDECOMP_PORTABLE_LIBS_ONLY)
    # Subconjunto portavel medido em Linux real (F1, container Ubuntu/GCC+Clang):
    # somente jpeg compila hoje (windows.h apenas sob USE_WINDOWS_MESSAGEBOX).
    # BLPFile/ConsoleBase/Images foram testados e EXCLUIDOS: falham por headers
    # transitivos, nao proprios - BlizzardCore/System/Lock/Lock.h (windows.h) e
    # Storm/H/Types.h|storm.h|stpl.h (STORMAPI/type_info.raw_name MSVC).
    # Os/Storm/Gx/rede/WoW ficam para #203/#205/#206; Base tambem depende de Storm.
    add_subdirectory(Engine/Source/jpeg)
else ()
    add_subdirectory(Engine/Source/BLPFile)
    add_subdirectory(Engine/Source/Base)
    add_subdirectory(Engine/Source/BlizzardCore)
    add_subdirectory(Engine/Source/ComSat)
    add_subdirectory(Engine/Source/ConsoleBase)
    add_subdirectory(Engine/Source/Event)
    add_subdirectory(Engine/Source/FFX)
    add_subdirectory(Engine/Source/Frame)
    add_subdirectory(Engine/Source/FrameScript)
    add_subdirectory(Engine/Source/FrameXML)
    add_subdirectory(Engine/Source/Gx)
    add_subdirectory(Engine/Source/Gxu)
    add_subdirectory(Engine/Source/Images)
    add_subdirectory(Engine/Source/jpeg)
    add_subdirectory(Engine/Source/lua-5.1)
    add_subdirectory(Engine/Source/Model2)
    add_subdirectory(Engine/Source/Os)
    add_subdirectory(Engine/Source/pcre)
    add_subdirectory(Engine/Source/Scrn)
    add_subdirectory(Engine/Source/Services)
    add_subdirectory(Engine/Source/ShaderEffect)
    add_subdirectory(Engine/Source/SoundEngine)
    add_subdirectory(Engine/Source/SteelseriesMouse)
    add_subdirectory(Engine/Source/Storm)
    add_subdirectory(Engine/Source/Tempest)
    add_subdirectory(WoW/Common)
    add_subdirectory(WoW/Source/Battlenet)
    add_subdirectory(WoW/Source/Console)
    add_subdirectory(WoW/Source/ConsoleDevice)
    add_subdirectory(WoW/Source/DB)
    add_subdirectory(WoW/Source/Game)
    add_subdirectory(WoW/Source/Glue)
    add_subdirectory(WoW/Source/Magic)
    add_subdirectory(WoW/Source/LiquidSystem)
    add_subdirectory(WoW/Source/Minigame)
    add_subdirectory(WoW/Source/Net)
    add_subdirectory(WoW/Source/Object)
    add_subdirectory(WoW/Source/ObjectAlloc)
    add_subdirectory(WoW/Source/ObjectMgrClient)
    add_subdirectory(WoW/Source/SoundInterface)
    add_subdirectory(WoW/Source/UIUtil)
    add_subdirectory(WoW/Source/Ui)
    add_subdirectory(WoW/Source/WorldClient)
    add_subdirectory(WoW/Source/WowServices)
    add_subdirectory(WoW/Source/WowSvcs)
    add_subdirectory(WoW/Source)
    if (WIN32)
            add_subdirectory(Tools/WowClient)
    endif ()
    if (WIN32 AND WOWDECOMP_ARCH_64)
            add_subdirectory(Tools/XvidDecoder)
    endif ()
endif () # WOWDECOMP_PORTABLE_LIBS_ONLY

if (TARGET Glue)
    add_dependencies(Glue WaystoneVersion)
endif ()
if (TARGET Ui)
    add_dependencies(Ui WaystoneVersion)
endif ()

foreach (target Wow WowClient MapViewer M2Viewer GxTest MpqTest BlpTest DbcTest AssetCheck)
    if (TARGET ${target})
        target_sources(${target} PRIVATE ${CMAKE_SOURCE_DIR}/waystone.rc)
    endif ()
endforeach ()

# Testes de unidade (obrigatórios para coverage de 98%+)
# Cobertura exige testes; define antes do add_subdirectory para nao ser tarde.
if (CMAKE_BUILD_TYPE STREQUAL "Coverage" OR CMAKE_COVERAGE)
    set(ENABLE_TESTS ON)
endif()

if (ENABLE_TESTS AND WOWDECOMP_PORTABLE_LIBS_ONLY)
    # wow_tests linka Os/Storm/BlizzardCore/WoW (nao portados, #203/#205/#206):
    # no subconjunto portavel o configure completa sem o executavel de testes.
    message(WARNING "WOWDECOMP_PORTABLE_LIBS_ONLY: Tests/ skipped (wow_tests depends on Os/Storm/WoW, not yet portable).")
elseif (ENABLE_TESTS)
    # enable_testing no diretorio raiz: sem isto o CTestTestfile fica so em
    # Tests/ e `ctest` na raiz da build nao encontra teste nenhum.
    enable_testing()
    add_subdirectory(Tests)
endif ()


