#include "gtest/gtest.h"
#include "Operations/Operation_2AxisTable.h"

using namespace testing;
using namespace OperationArchitecture;

namespace UnitTests
{
	class Operation_2AxisTableTests : public Test
	{
	protected:
		struct Image
		{
			Operation_2AxisTableConfig config;
			float xAxis[10];
			float yAxis[4];
			float table[40];
		};
		static_assert(sizeof(Image) == 220);

		const Image _image{
			{10, 4, VariableType::FLOAT, 0},
			{0, 0.33f, 0.66f, 0.99f, 1.32f, 1.65f, 1.98f, 2.31f, 2.64f, 2.97f},
			{0, 1.1f, 2.2f, 3.3f},
			{
				-10,  0, 10, 20, 30, 40, 50,  60,  70,  80,
				  0, 10, 20, 30, 40, 50, 60,  70,  80,  90,
				 10, 20, 30, 40, 50, 60, 70,  80,  90, 100,
				 20, 30, 40, 50, 60, 70, 80,  90, 100, 110
			}
		};
		Instance<Operation_2AxisTable> _operation{&_image.config};
	};

	TEST_F(Operation_2AxisTableTests, ConfigsAreCorrect)
	{
		ASSERT_EQ(&_image.xAxis[0], _image.config.XAxis());
		ASSERT_EQ(&_image.yAxis[0], _image.config.YAxis());
		ASSERT_EQ(&_image.table[0], _image.config.Table<float>());
		ASSERT_EQ(-10, _image.config.Table<float>()[0]);
		ASSERT_TRUE(_image.config.Validate(sizeof(_image)));
		ASSERT_FALSE(_image.config.Validate(sizeof(_image) - sizeof(float)));
	}

	TEST_F(Operation_2AxisTableTests, AlignsUint64CellsAfterBothAxes)
	{
		struct alignas(8)
		{
			Operation_2AxisTableConfig config;
			float xAxis[2];
			float yAxis[2];
			uint64_t cells[4];
		} image{{2, 2, UINT64, 0}, {0, 1}, {0, 1}, {10, 20, 30, 40}};
		ASSERT_TRUE(image.config.Validate(sizeof(image)));
		EXPECT_EQ(image.cells, image.config.Table<uint64_t>());
		Instance<Operation_2AxisTable> operation{&image.config};
		EXPECT_EQ(25u, static_cast<uint64_t>(operation.Execute(0.5f, 0.5f)));
	}

	TEST_F(Operation_2AxisTableTests, RejectsUnsortedAxes)
	{
		Image image = _image;
		image.xAxis[3] = -1;
		EXPECT_FALSE(image.config.Validate(sizeof(image)));
		image = _image;
		image.yAxis[2] = -1;
		EXPECT_FALSE(image.config.Validate(sizeof(image)));
	}

	TEST_F(Operation_2AxisTableTests, WhenGettingValueInTable_ThenCorrectValueIsReturned)
	{
		ASSERT_EQ(-10, static_cast<int8_t>(_operation.Execute(static_cast<uint8_t>(0), static_cast<int8_t>(0))));
		ASSERT_EQ(20, static_cast<uint8_t>(_operation.Execute(static_cast<float>(0.99f), static_cast<uint16_t>(0))));
		ASSERT_EQ(0, static_cast<uint16_t>(_operation.Execute(static_cast<double>(0.33f), static_cast<int16_t>(0))));
		ASSERT_NEAR(-1.25f, static_cast<float>(_operation.Execute(static_cast<float>(0.28875f), static_cast<uint32_t>(0))), 0.001f);
		ASSERT_EQ(0, static_cast<uint16_t>(_operation.Execute(static_cast<int32_t>(0), static_cast<float>(1.1f))));
		ASSERT_EQ(30, static_cast<uint16_t>(_operation.Execute(static_cast<float>(0.99f), static_cast<float>(1.1f))));
		ASSERT_EQ(10, static_cast<int32_t>(_operation.Execute(static_cast<float>(0.33f), static_cast<float>(1.1f))));
		ASSERT_NEAR(8.75f, static_cast<float>(_operation.Execute(static_cast<float>(0.28875f), static_cast<float>(1.1f))), 0.001f);
	}

	TEST_F(Operation_2AxisTableTests, WhenGettingValueAboveMaxValue_ThenCorrectValueIsReturned)
	{
		ASSERT_EQ(80, static_cast<uint64_t>(_operation.Execute(static_cast<float>(100.0f), static_cast<uint64_t>(0))));
	}

	TEST_F(Operation_2AxisTableTests, WhenGettingValueBelowMinValue_ThenCorrectValueIsReturned)
	{
		ASSERT_EQ(-10, static_cast<int64_t>(_operation.Execute(static_cast<float>(-1.0f), static_cast<uint64_t>(0))));
	}
}
