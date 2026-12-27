# Testes do projeto WoW 3.3.5a
# Objetivo: 98%+ de cobertura de código

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG f8d7d77c06936315286eb55f8de22cd23c188571 # v1.14.0 (pinned SHA)
  FIND_PACKAGE_ARGS NAMES GTest
)

# Para Windows: evitar instalar em sistema
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

# Testes de unidade para componentes específicos
add_executable(wow_tests
    WorldClient_tests.cpp
    WowServices_tests.cpp
    Game_tests.cpp
    Game_time_tests.cpp
    Net_tests.cpp
    Object_tests.cpp
    WowSvcs_tests.cpp
    Base_tests.cpp
    Movement_tests.cpp
    Images_tests.cpp
    AbiBaseline_tests.cpp
    TestStubs.cpp
    # Necessario para os testes reais de WowTime sem linkar a WoWCommon inteira
    # (que arrastaria o cliente todo).
    ${CMAKE_SOURCE_DIR}/WoW/Common/WowTime.cpp
)

target_include_directories(wow_tests PRIVATE
    ${CMAKE_SOURCE_DIR}
)

# Subconjunto original + provedores dos simbolos que Base/WowServices/
# ObjectAlloc referenciam e ninguem resolvia (SMemAlloc/SCritSect/SARC4
# do Storm). Nao linkar o conjunto inteiro do WowClient: Tempest duplica
# Clamp (Base) e varias libs referenciam globais definidos apenas nas
# fontes do executavel (WoW/Source/*.cpp), ex. s_locale.
target_link_libraries(wow_tests PRIVATE
    GTest::gtest_main
    Base
    WowServices
    WorldClient
    Game
    Net
    Object
    WowSvcs
    ObjectAlloc
    Services
    Storm
    BlizzardCore
    Os
    Tempest
    Images
    jpeg
)

# Habilitar cobertura para SonarQube (MSVC)
# /Od /Zi (compile) e /DEBUG:FULL /PROFILE (link) ja vem das opcoes de
# diretorio do CMakeLists pai; /PROFILE e opcao de linker (como compile
# option o cl gera D9002). Sem _DEBUG aqui: ele muda _ITERATOR_DEBUG_LEVEL/
# RuntimeLibrary dos objetos de teste e quebra o link (LNK2038) contra as
# libs e o gtest, compilados no runtime padrao Release (/MT).
if (MSVC AND CMAKE_BUILD_TYPE STREQUAL "Coverage")
    target_link_options(wow_tests PRIVATE /PROFILE)
endif()

include(GoogleTest)
gtest_discover_tests(wow_tests)

