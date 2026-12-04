#pragma once

#include <gtest/gtest.h>

#ifdef _DEBUG
#define _CRTDBG_MAP_ALLOC
#include <cstdlib>
#include <crtdbg.h>
#include <iostream>
#endif

class LeakCheckedTest : public ::testing::Test
{

#ifdef _DEBUG
private:
    _CrtMemState startState{};
#endif

protected:
    void SetUp() override
    {
    #ifdef _DEBUG
        // Record the heap state before the test body runs.
        _CrtMemCheckpoint(&startState);
    #endif
    }

    void TearDown() override
    {
    #ifdef _DEBUG
        _CrtMemState endState{};
        _CrtMemState difference{};

        // Record the heap state after the test body finishes.
        _CrtMemCheckpoint(&endState);

        bool leakDetected =
            _CrtMemDifference(
                &difference, &startState, &endState) != 0;

        if (leakDetected)
        {
            std::cerr
                << "[LEAK DETECTED] Test: "
                << ::testing::UnitTest::GetInstance()
                       ->current_test_info()->name()
                << '\n';

            _CrtMemDumpStatistics(&difference);

            ADD_FAILURE()
                << "CRT debug heap detected a memory leak.";
        }
    #endif
    }
    
};
