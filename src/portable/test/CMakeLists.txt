# GoogleTest はパッケージマネージャーで導入したものを使う。
#   macOS: brew install googletest
#   Ubuntu: apt install libgtest-dev libgmock-dev
find_package(GTest CONFIG REQUIRED)

set(TESTS1_DIR "${CMAKE_SOURCE_DIR}/src/test/cpp/tests1")
set(TEST_RESOURCES_DIR "${CMAKE_SOURCE_DIR}/src/test/resources")

# 非 Windows 環境向けに書いたテスト
set(TESTS_PORTABLE_SOURCES
  ${CMAKE_CURRENT_SOURCE_DIR}/test_main.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/test-crt_compat.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/test-win32_compat.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/test-text_width.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/test-string_resource.cpp
)

# Windows 版 (tests1) のテストのうち、移植済みのコア部分だけで動くもの
set(TESTS1_PORTED_SOURCES
  ${TEST_RESOURCES_DIR}/printECodeType.cpp
  ${TEST_RESOURCES_DIR}/printEEolType.cpp
  ${TEST_RESOURCES_DIR}/printEFunctionCode.cpp
)
foreach(name IN ITEMS
    test-ceol
    test-cfuncinfoarr
    test-clayoutint
    test-cmemory
    test-cnative
    test-codechecker
    test-cdecode
    test-cdocline
    test-cwordparse
    test-int2dec
    test-is_mailaddress
    test-statictype
    test-string_ex
    test-zoom
  )
  list(APPEND TESTS1_PORTED_SOURCES "${TESTS1_DIR}/${name}.cpp")
endforeach()

add_executable(tests_portable
  ${TESTS_PORTABLE_SOURCES}
  ${TESTS1_PORTED_SOURCES}
)

target_include_directories(tests_portable
  PRIVATE
    "${TEST_RESOURCES_DIR}"
)

# tests1 の pch.h が前提とするヘッダーを、全テストの先頭で取り込む
target_compile_options(tests_portable
  PRIVATE
    -include "${CMAKE_CURRENT_SOURCE_DIR}/include/portable_test_prelude.h"
)

target_link_libraries(tests_portable
  PRIVATE
    sakura_portable_core
    GTest::gmock
    GTest::gtest
)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  set_source_files_properties(${TESTS1_PORTED_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")
endif()

# tests1 のテストのうち、非 Windows 環境では失敗することが分かっているもの。
# いずれもテストコード中の L"\U0001F6B9" のような BMP 外の文字リテラルが原因で、
# wchar_t が 32bit の環境ではサロゲートペアではなく 1 要素になるため。
# (エディタ本体のコードには BMP 外のワイド文字リテラルはない。docs/macos-port.md 参照)
set(TESTS_PORTABLE_KNOWN_FAILURES
  CNativeW.GetSizeOfChar_SurrogatePair
  CNativeW.GetSizeOfChar_IVS
  CNativeW.GetCharPrev_Bugs_Preview
  ConvertToUtf32.SurrogatePair
  IsVariationSelector.VariationSelectorCheck
)
list(JOIN TESTS_PORTABLE_KNOWN_FAILURES ":" known_failures)

add_test(NAME tests_portable
  COMMAND tests_portable "--gtest_filter=-${known_failures}"
)
