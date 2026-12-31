#include "gtest/gtest.h"
#include "Operations/Operation_Polynomial.h"

using namespace testing;
using namespace OperationArchitecture;

namespace UnitTests
{
	class Operation_PolynomialTests : public Test
	{
	protected:
		struct Image
		{
			Operation_PolynomialConfig config;
			float coefficients[4];
		};
		static_assert(sizeof(Image) == 28);

		const Image _image{
			{-40, 150, 4, {}},
			{-10, 10, 10, 10}
		};
		Instance<Operation_Polynomial> _operation{&_image.config};
	};

	TEST_F(Operation_PolynomialTests, ConfigsAreCorrect)
	{
		ASSERT_EQ(&_image.coefficients[0], _image.config.Coefficients());
		ASSERT_TRUE(_image.config.Validate(sizeof(_image)));
		ASSERT_FALSE(_image.config.Validate(sizeof(_image) - sizeof(float)));
	}

	TEST_F(Operation_PolynomialTests, WhenGettingValueWithinLimits_ThenCorrectValueIsReturned)
	{
		ASSERT_FLOAT_EQ(-10, static_cast<float>(_operation.Execute(0.0f)));

		ASSERT_FLOAT_EQ(20, static_cast<float>(_operation.Execute(1.0f)));

		ASSERT_FLOAT_EQ(-1.25f, static_cast<float>(_operation.Execute(0.5f)));
	}

	TEST_F(Operation_PolynomialTests, WhenGettingValueAboveMaxValue_ThenCorrectValueIsReturned)
	{
		ASSERT_FLOAT_EQ(150, static_cast<float>(_operation.Execute(100.0f)));
	}

	TEST_F(Operation_PolynomialTests, SingleCoefficientIsConstant)
	{
		const Image image{{-40, 150, 1, {}}, {7}};
		Instance<Operation_Polynomial> operation{&image.config};
		EXPECT_FLOAT_EQ(7, static_cast<float>(operation.Execute(-2.0f)));
	}

	TEST_F(Operation_PolynomialTests, CoefficientsAreStoredInAscendingPowerOrder)
	{
		const Image image{{-100, 100, 4, {}}, {1, -2, 3, -4}};
		Instance<Operation_Polynomial> operation{&image.config};
		EXPECT_FLOAT_EQ(49, static_cast<float>(operation.Execute(-2.0f)));
		EXPECT_FLOAT_EQ(-23, static_cast<float>(operation.Execute(2.0f)));
	}

	TEST_F(Operation_PolynomialTests, WhenGettingValueBelowMinValue_ThenCorrectValueIsReturned)
	{
		ASSERT_FLOAT_EQ(-40, static_cast<float>(_operation.Execute(-100.0f)));
	}
}
