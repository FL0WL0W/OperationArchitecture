#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "Operations/Operation_FaultDetection.h"
using namespace testing;
using namespace OperationArchitecture;

namespace UnitTests
{
	class Operation_FaultDetectionTests : public Test
	{
		protected:
		Operation_FaultDetection::Config *_config;
		std::unique_ptr<Instance<Operation_FaultDetection>> _operation;

		~Operation_FaultDetectionTests() { free(_config); }

		Operation_FaultDetectionTests()
		{
			size_t expectedSize = sizeof(Operation_FaultDetection::Config);
			_config = (Operation_FaultDetection::Config *)malloc(expectedSize);

			_config->MaxValue = 150;
			_config->MinValue = -40;
			_config->DefaultValue = 4;

			_operation = std::make_unique<Instance<Operation_FaultDetection>>(_config);
		}
	};

	TEST_F(Operation_FaultDetectionTests, ConfigsAreCorrect)
	{
		ASSERT_EQ(12u, sizeof(*_config));
	}

	TEST_F(Operation_FaultDetectionTests, WhenGettingValueWithinLimits_ThenCorrectValueIsReturned)
	{
		ASSERT_EQ(20, static_cast<int>(_operation->Execute(20)));
		ASSERT_EQ(-40, static_cast<int>(_operation->Execute(-40)));
		ASSERT_EQ(150, static_cast<int>(_operation->Execute(150)));
	}

	TEST_F(Operation_FaultDetectionTests, WhenGettingValueAboveMaxValue_ThenCorrectValueIsReturned)
	{
		ASSERT_EQ(4, static_cast<int>(_operation->Execute(151)));
	}

	TEST_F(Operation_FaultDetectionTests, WhenGettingValueBelowMinValue_ThenCorrectValueIsReturned)
	{
		ASSERT_EQ(4, static_cast<int>(_operation->Execute(-41)));
	}
}
