#include "gtest/gtest.h"
#include "InstructionImage.h"

using namespace OperationArchitecture;

namespace
{
    TEST(ControlOperationTests, SlewRateSeedsFromTargetAndLimitsEachDirection)
    {
        Operation_SlewRate slew;
        Variable output;
        Variable target = 20;
        Variable rise = 5;
        Variable fall = 10;
        Variable dt = 0;
        Variable *args[]{&output, &target, &rise, &fall, &dt};
        slew.Execute(args);
        EXPECT_FLOAT_EQ(20, float(output));
        target = 40;
        slew.Execute(args);
        EXPECT_FLOAT_EQ(20, float(output));
        dt = 0.5f;
        slew.Execute(args);
        EXPECT_FLOAT_EQ(22.5f, float(output));
        target = 15;
        slew.Execute(args);
        EXPECT_FLOAT_EQ(17.5f, float(output));
        slew.Execute(args);
        EXPECT_FLOAT_EQ(15, float(output));
    }

    TEST(ControlOperationTests, IntegratorClampsItsStoredValueAndResetsImmediately)
    {
        Operation_Integrator integrate;
        Variable sum;
        Variable error = 2;
        Variable gain = 0.5f;
        Variable minimum = -1;
        Variable maximum = 1;
        Variable dt = 0.25f;
        Variable reset = false;
        Variable *args[]{&sum, &error, &gain, &minimum, &maximum, &dt, &reset};
        integrate.Execute(args);
        EXPECT_FLOAT_EQ(0.25f, float(sum));
        for (int i = 0; i < 10; ++i) integrate.Execute(args);
        EXPECT_FLOAT_EQ(1, float(sum));
        error = -2;
        integrate.Execute(args);
        EXPECT_FLOAT_EQ(0.75f, float(sum));
        for (int i = 0; i < 10; ++i) integrate.Execute(args);
        EXPECT_FLOAT_EQ(-1, float(sum));
        dt = 0;
        error = 2;
        integrate.Execute(args);
        EXPECT_FLOAT_EQ(-1, float(sum));
        reset = true;
        integrate.Execute(args);
        EXPECT_FLOAT_EQ(0, float(sum));
        dt = 1;
        integrate.Execute(args);
        EXPECT_FLOAT_EQ(0, float(sum));
    }

    TEST(ControlOperationTests, FilterUsesElapsedTimeAndHoldsBetweenSamples)
    {
        Operation_ExponentialFilter filter;
        Variable output;
        Variable input = 40;
        Variable tau = 0.03f;
        Variable dt = 0;
        Variable *args[]{&output, &input, &tau, &dt};
        filter.Execute(args);
        EXPECT_FLOAT_EQ(40, float(output));
        input = 100;
        filter.Execute(args);
        EXPECT_FLOAT_EQ(40, float(output));
        dt = 0.01f;
        filter.Execute(args);
        EXPECT_FLOAT_EQ(55, float(output));
        dt = 0.03f;
        filter.Execute(args);
        EXPECT_FLOAT_EQ(77.5f, float(output));
        tau = 0;
        filter.Execute(args);
        EXPECT_FLOAT_EQ(100, float(output));
    }

    TEST(ControlOperationTests, DerivativeRetainsLastAcceptedInputAndRate)
    {
        Operation_Derivative derivative;
        Variable output;
        Variable input;
        Variable dt;
        Variable *args[]{&output, &input, &dt};
        auto sample = [&](float value, float seconds) {
            input = value;
            dt = seconds;
            derivative.Execute(args);
            return float(output);
        };
        EXPECT_FLOAT_EQ(0, sample(10, 0));
        EXPECT_FLOAT_EQ(500, sample(15, 0.01f));
        EXPECT_FLOAT_EQ(500, sample(100, 0));
        EXPECT_FLOAT_EQ(500, sample(100, -1));
        EXPECT_FLOAT_EQ(-250, sample(10, 0.02f));
        EXPECT_FLOAT_EQ(0, sample(NAN, 0.01f));
        EXPECT_FLOAT_EQ(0, sample(80, 0.01f));
        EXPECT_FLOAT_EQ(100, sample(81, 0.01f));
    }

    TEST(ControlOperationTests, PIDCombinesExternalTermsAndLimitsTheResult)
    {
        const Operation_PID pid;
        EXPECT_FLOAT_EQ(8, pid.Execute(2, 3, 4, 2, 4, -2, -10, 10));
        EXPECT_FLOAT_EQ(10, pid.Execute(2, 3, 4, 2, 4, 0, -10, 10));
        EXPECT_FLOAT_EQ(-10, pid.Execute(2, 3, 4, 0, 0, -3, -10, 10));
    }

    TEST(ControlOperationTests, DerivativeOnMeasurementAvoidsSetpointKick)
    {
        const Operation_PID pid;
        Operation_Derivative derivative;
        Variable speedRate;
        Variable measured;
        Variable dt = 0.01f;
        Variable *args[]{&speedRate, &measured, &dt};
        auto update = [&](float target, float rpm) {
            measured = rpm;
            derivative.Execute(args);
            return pid.Execute(target - rpm, 0, speedRate, 0.1f, 0, -0.005f, -30, 30);
        };
        EXPECT_FLOAT_EQ(0, update(800, 800));
        EXPECT_FLOAT_EQ(10, update(900, 800));
        EXPECT_FLOAT_EQ(0, float(speedRate));
        EXPECT_FLOAT_EQ(4, update(900, 810));
        EXPECT_FLOAT_EQ(1000, float(speedRate));
    }

    TEST(ControlOperationTests, IndependentDerivativesShareTimingAndResetOnReload)
    {
        static VariableMap variables;
        static Interpreter interpreter;
        constexpr auto &entries = CoreOperations<&variables, &interpreter>;
        InstructionImage image;
        const auto group = image.openGroup(2);
        image.package({1, 3, 5}, [&] { image.leaf(10029); });
        image.package({2, 4, 5}, [&] { image.leaf(10029); });
        image.close(group);
        Root root{};
        for (int pass = 0; pass < 2; ++pass)
        {
            ASSERT_TRUE(interpreter.Load(image.words.data(), image.bytes(), image.operations(),
                entries.data(), entries.size(), &root, 1, &variables, 5));
            ASSERT_EQ(2u, interpreter.InstanceCount());
            Operation<&interpreter> run{root.Address};
            *variables.Get(3) = 10;
            *variables.Get(4) = 20;
            *variables.Get(5) = 0.5f;
            run.Execute();
            EXPECT_FLOAT_EQ(0, float(*variables.Get(1)));
            EXPECT_FLOAT_EQ(0, float(*variables.Get(2)));
            *variables.Get(3) = 12;
            *variables.Get(4) = 15;
            run.Execute();
            EXPECT_FLOAT_EQ(4, float(*variables.Get(1)));
            EXPECT_FLOAT_EQ(-10, float(*variables.Get(2)));
            interpreter.Clear();
        }
    }
}
