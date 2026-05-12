#include <gtest/gtest.h>
#include <iostream>
#include <QCoreApplication>
#include <ctime>

int main(int argc, char** argv) {
    std::cout << "--- Custom Test Main Starting... ---" << std::endl;
    QCoreApplication app(argc, argv);

    srand(42);

    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}