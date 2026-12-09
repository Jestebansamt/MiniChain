cmake_minimum_required(VERSION 3.20)
project(MiniChain LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)  # la minería en Debug es varias veces más lenta
endif()

find_package(OpenSSL 3 REQUIRED)
find_package(GTest REQUIRED)

function(minichain_warnings target)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endfunction()

# Una biblioteca por capa. Las dependencias entre targets reflejan la regla
# de arquitectura: todo apunta al dominio, y solo infrastructure ve OpenSSL.

add_library(minichain_domain STATIC
  src/domain/AccountState.cpp
  src/domain/Address.cpp
  src/domain/Block.cpp
  src/domain/BlockRules.cpp
  src/domain/Bytes.cpp
  src/domain/Chain.cpp
  src/domain/Genesis.cpp
  src/domain/ProofOfWork.cpp
  src/domain/Transaction.cpp
  src/domain/Wallet.cpp)
target_include_directories(minichain_domain PUBLIC src)
minichain_warnings(minichain_domain)

add_library(minichain_application STATIC
  src/application/Network.cpp
  src/application/Node.cpp)
target_link_libraries(minichain_application PUBLIC minichain_domain)
minichain_warnings(minichain_application)

add_library(minichain_infrastructure STATIC
  src/infrastructure/JsonlEventSink.cpp
  src/infrastructure/OpenSslEcdsa.cpp
  src/infrastructure/OpenSslSha256.cpp)
target_link_libraries(minichain_infrastructure PUBLIC minichain_domain PRIVATE OpenSSL::Crypto)
minichain_warnings(minichain_infrastructure)

add_executable(minichain
  src/presentation/ConsoleEventSink.cpp
  src/presentation/Demo.cpp
  src/presentation/main.cpp)
target_link_libraries(minichain PRIVATE minichain_application minichain_infrastructure)
minichain_warnings(minichain)

enable_testing()
add_executable(minichain_tests
  tests/account_test.cpp
  tests/chain_test.cpp
  tests/transaction_test.cpp)
target_link_libraries(minichain_tests PRIVATE minichain_infrastructure GTest::gtest_main)
minichain_warnings(minichain_tests)
include(GoogleTest)
gtest_discover_tests(minichain_tests DISCOVERY_MODE PRE_TEST)

# MSYS2: copia junto a los .exe las DLL que necesitan, para ejecutarlos sin tocar el PATH.
if(MINGW)
  get_filename_component(_toolchain_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
  set(_runtime_dlls)
  foreach(dll libcrypto-3-x64.dll libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll
              libgtest.dll libgtest_main.dll)
    if(EXISTS "${_toolchain_bin}/${dll}")
      list(APPEND _runtime_dlls "${_toolchain_bin}/${dll}")
    endif()
  endforeach()
  if(_runtime_dlls)
    foreach(exe minichain minichain_tests)
      add_custom_command(TARGET ${exe} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${_runtime_dlls} $<TARGET_FILE_DIR:${exe}>)
    endforeach()
  endif()
endif()
