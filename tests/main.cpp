#include <gtest/gtest.h>
#include <sodium.h>
#include <QApplication>

int main(int argc, char **argv) {
    // Initialize libsodium
    if (sodium_init() < 0) {
        return 1;
    }

    ::testing::InitGoogleTest(&argc, argv);
    
    // Some Qt classes require a QCoreApplication or QApplication instance
    // Use generic arguments to avoid interfering with command line args parsing if any
    int qtArgc = 1;
    char* qtArgv[] = { (char*)"passmanager_tests", nullptr };
    QApplication app(qtArgc, qtArgv);

    return RUN_ALL_TESTS();
}
