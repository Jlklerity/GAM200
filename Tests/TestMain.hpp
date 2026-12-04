#pragma once
#include <iostream>
#include <exception>

#define RUN_TEST(test_func) \
    do { \
        std::cout << "\n[ RUN      ] " << #test_func << "\n"; \
        try { \
            test_func(); \
            std::cout << "[       OK ] " << #test_func << "\n"; \
        } catch (const std::exception& e) { \
            std::cerr << "[  FAILED  ] " << #test_func << " failed with exception: " << e.what() << "\n"; \
            throw; \
        } catch (...) { \
            std::cerr << "[  FAILED  ] " << #test_func << " failed with unknown exception\n"; \
            throw; \
        } \
    } while(0)