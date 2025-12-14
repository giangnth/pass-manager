cmake_minimum_required(VERSION 3.20)
project(PassManager VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Dependencies
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Sql
    Concurrent
    Network
)
find_package(PkgConfig REQUIRED)

# Libsodium for Secure Memory & Crypto
pkg_check_modules(SODIUM REQUIRED libsodium)

# SQLCipher for Database
pkg_check_modules(SQLCIPHER REQUIRED sqlcipher)
pkg_check_modules(LIBSECRET REQUIRED libsecret-1)

# Project Sources
set(PROJECT_SOURCES
    src/main.cpp
    src/ui/windows/MainWindow.cpp
    src/ui/windows/MainWindow.h
    src/core/crypto/SecureString.cpp
    src/core/crypto/SecureString.h
    src/core/crypto/CryptoManager.cpp
    src/core/crypto/TOTPGenerator.cpp
    src/core/crypto/CryptoManager.h
    src/core/database/DatabaseManager.cpp
    src/core/database/DatabaseManager.h
    src/core/models/PasswordEntry.cpp
    src/core/models/PasswordEntry.h
    src/core/repositories/PasswordRepository.cpp
    src/core/repositories/PasswordRepository.h
    src/core/services/PasswordService.cpp
    src/core/services/PasswordService.h
    src/core/services/ImportExportManager.cpp
    src/core/network/OAuth2Manager.cpp
    src/core/network/DriveClient.cpp
    src/core/sync/SyncManager.cpp
    src/utils/PasswordGenerator.cpp
    src/utils/PasswordGenerator.h
    src/ui/dialogs/AddEntryDialog.cpp
    src/ui/dialogs/AddEntryDialog.h
    src/core/security/KeyringManager.cpp
    src/core/security/KeyringManager.h
    src/core/security/SecurityMonitor.cpp
    src/core/security/SecurityMonitor.h
    src/core/security/RecoveryManager.cpp
    src/ui/dialogs/LoginDialog.cpp
    src/ui/dialogs/RecoveryDialog.cpp
    src/ui/dialogs/LoginDialog.h
    src/ui/dialogs/SetupDialog.cpp
    src/ui/dialogs/AboutDialog.cpp
    src/ui/dialogs/TOTPSetupDialog.cpp
    src/ui/widgets/TOTPWidget.cpp
    src/ui/widgets/EntryDetailWidget.cpp
    src/ui/widgets/SecureLineEdit.cpp
    src/core/models/SecureNote.cpp
    src/core/models/CreditCard.cpp
    src/core/repositories/SecureNoteRepository.cpp
    src/core/repositories/CreditCardRepository.cpp
    src/core/repositories/CategoryRepository.cpp
    src/core/utils/Logger.cpp
    src/utils/ThemeManager.cpp
    src/utils/AnimationController.cpp
    src/utils/ShortcutManager.cpp
    src/utils/SystemTrayManager.cpp
    src/utils/NotificationManager.cpp
    src/core/services/AdvancedSearchEngine.cpp
    src/core/services/AnalyticsManager.cpp
)

# Executable
add_executable(PassManager ${PROJECT_SOURCES})

# Include Directories
target_include_directories(PassManager PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${SODIUM_INCLUDE_DIRS}
    ${SQLCIPHER_INCLUDE_DIRS}
    ${LIBSECRET_INCLUDE_DIRS}
)

# Linking
target_link_libraries(PassManager PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Concurrent
    Qt6::Network
    ${SODIUM_LIBRARIES}
    ${SQLCIPHER_LIBRARIES}
    ${LIBSECRET_LIBRARIES}
)

# Test Executable
add_executable(repro_login src/tests/repro_login.cpp src/core/database/DatabaseManager.cpp src/core/crypto/SecureString.cpp)
target_include_directories(repro_login PRIVATE 
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/core/network
    ${CMAKE_SOURCE_DIR}/src/core/sync
    ${SQLCIPHER_INCLUDE_DIRS}
    ${SODIUM_INCLUDE_DIRS}
)
target_link_libraries(repro_login PRIVATE Qt6::Core Qt6::Sql ${SQLCIPHER_LIBRARIES} sodium)
target_compile_definitions(repro_login PRIVATE -DSQLITE_HAS_CODEC)

# Auth Flow Test
add_executable(TestAuthFlow 
    src/tests/TestAuthFlow.cpp 
    src/core/database/DatabaseManager.cpp 
    src/core/crypto/SecureString.cpp
    src/core/crypto/CryptoManager.cpp
    src/core/models/PasswordEntry.cpp
    src/core/models/SecureNote.cpp
    src/core/models/CreditCard.cpp
    src/core/repositories/PasswordRepository.cpp
    src/core/services/PasswordService.cpp
)
target_include_directories(TestAuthFlow PRIVATE 
    ${CMAKE_SOURCE_DIR}/src
    ${SQLCIPHER_INCLUDE_DIRS}
    ${SODIUM_INCLUDE_DIRS}
)
target_link_libraries(TestAuthFlow PRIVATE Qt6::Core Qt6::Sql ${SQLCIPHER_LIBRARIES} ${SODIUM_LIBRARIES})
target_compile_definitions(TestAuthFlow PRIVATE -DSQLITE_HAS_CODEC -DSODIUM_STATIC)

# Sync & Recovery Test
add_executable(TestSyncAndRecovery 
    src/tests/TestSyncAndRecovery.cpp
    src/core/security/RecoveryManager.cpp
    src/core/database/DatabaseManager.cpp
    src/core/crypto/CryptoManager.cpp
    src/core/crypto/SecureString.cpp
    src/core/repositories/PasswordRepository.cpp
    src/core/models/PasswordEntry.cpp
    src/core/models/SecureNote.cpp
    src/core/models/CreditCard.cpp
)
target_include_directories(TestSyncAndRecovery PRIVATE 
    ${CMAKE_SOURCE_DIR}/src
    ${SQLCIPHER_INCLUDE_DIRS}
    ${SODIUM_INCLUDE_DIRS}
)
target_link_libraries(TestSyncAndRecovery PRIVATE Qt6::Core Qt6::Sql Qt6::Network ${SQLCIPHER_LIBRARIES} ${SODIUM_LIBRARIES})
target_compile_definitions(TestSyncAndRecovery PRIVATE -DSQLITE_HAS_CODEC -DSODIUM_STATIC)



# Definitions
target_compile_definitions(PassManager PRIVATE
    -DSODIUM_STATIC
    -DSQLITE_HAS_CODEC
)

# Phase 5 Test
add_executable(TestPhase5 
    src/tests/TestPhase5.cpp
    src/core/database/DatabaseManager.cpp
    src/core/crypto/CryptoManager.cpp
    src/core/crypto/SecureString.cpp
    src/core/repositories/PasswordRepository.cpp
    src/core/repositories/SecureNoteRepository.cpp
    src/core/repositories/CreditCardRepository.cpp
    src/core/models/PasswordEntry.cpp
    src/core/models/SecureNote.cpp
    src/core/models/CreditCard.cpp
)
target_include_directories(TestPhase5 PRIVATE 
    ${CMAKE_SOURCE_DIR}/src
    ${SQLCIPHER_INCLUDE_DIRS}
    ${SODIUM_INCLUDE_DIRS}
)
target_link_libraries(TestPhase5 PRIVATE Qt6::Core Qt6::Sql ${SQLCIPHER_LIBRARIES} ${SODIUM_LIBRARIES})
target_compile_definitions(TestPhase5 PRIVATE -DSQLITE_HAS_CODEC -DSODIUM_STATIC)

# Phase 2 Core Test
add_executable(TestPhase2Core 
    src/tests/TestPhase2Core.cpp
    src/core/database/DatabaseManager.cpp
    src/core/crypto/CryptoManager.cpp
    src/core/crypto/SecureString.cpp
    src/core/repositories/PasswordRepository.cpp
    src/core/repositories/CategoryRepository.cpp
    src/core/models/PasswordEntry.cpp
    src/core/models/SecureNote.cpp
    src/core/models/CreditCard.cpp
    src/core/services/ImportExportManager.cpp
)
target_include_directories(TestPhase2Core PRIVATE 
    ${CMAKE_SOURCE_DIR}/src
    ${SQLCIPHER_INCLUDE_DIRS}
    ${SODIUM_INCLUDE_DIRS}
)
target_link_libraries(TestPhase2Core PRIVATE Qt6::Core Qt6::Sql ${SQLCIPHER_LIBRARIES} ${SODIUM_LIBRARIES})
target_compile_definitions(TestPhase2Core PRIVATE -DSQLITE_HAS_CODEC -DSODIUM_STATIC)

# --- Testing Phase 7 ---
enable_testing()

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Test Executable
add_executable(passmanager_tests
    tests/main.cpp
    tests/crypto/CryptoTests.cpp
    tests/database/DatabaseTests.cpp
    tests/models/ModelTests.cpp
    tests/performance/PerformanceTests.cpp
    tests/performance/ConcurrencyTests.cpp
    tests/security/SecurityTests.cpp
    # Core Sources (Re-included)
    src/core/security/RateLimiter.cpp
    src/core/security/PasswordStrengthAnalyzer.cpp
    src/core/crypto/SecureString.cpp
    src/core/crypto/CryptoManager.cpp
    src/core/database/DatabaseManager.cpp
    src/core/models/PasswordEntry.cpp
    src/core/repositories/PasswordRepository.cpp
    src/core/repositories/SecureNoteRepository.cpp
    src/core/repositories/CreditCardRepository.cpp
    src/core/repositories/CategoryRepository.cpp
    src/core/network/OAuth2Manager.cpp
    src/core/network/DriveClient.cpp
    src/core/sync/SyncManager.cpp
    src/utils/SystemTrayManager.cpp
    src/utils/NotificationManager.cpp
    src/core/services/AdvancedSearchEngine.cpp
    src/core/services/AnalyticsManager.cpp
    src/core/utils/Logger.cpp
    src/core/models/SecureNote.cpp
    src/core/models/CreditCard.cpp
    src/core/services/PasswordService.cpp
    src/core/services/ImportExportManager.cpp
    src/core/security/KeyringManager.cpp
    src/core/security/SecurityMonitor.cpp
    src/core/security/RecoveryManager.cpp
    src/utils/PasswordGenerator.cpp
    src/core/crypto/TOTPGenerator.cpp
)

target_link_libraries(passmanager_tests
    PRIVATE
    GTest::gtest_main
    Qt6::Core
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
    Qt6::Concurrent
    ${SODIUM_LIBRARIES}
    ${SQLCIPHER_LIBRARIES}
    ${LIBSECRET_LIBRARIES}
)

target_include_directories(passmanager_tests PRIVATE 
    src
    ${SODIUM_INCLUDE_DIRS}
    ${SQLCIPHER_INCLUDE_DIRS}
    ${LIBSECRET_INCLUDE_DIRS}
)
target_compile_definitions(passmanager_tests PRIVATE -DSQLITE_HAS_CODEC -DSODIUM_STATIC)
