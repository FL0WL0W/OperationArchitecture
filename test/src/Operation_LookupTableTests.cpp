#include "gtest/gtest.h"
#include "Operations/Operation_LookupTable.h"

using namespace testing;
using namespace OperationArchitecture;

namespace UnitTests
{
	class Operation_LookupTableTests : public Test
	{
	protected:
		struct Image
		{
			Operation_LookupTable::Config config;
			float xAxis[11];
			float table[11];
		};
		static_assert(sizeof(Image) == 92);

		const Image _image{
			{11, VariableType::FLOAT, 0},
			{0, 0.33f, 0.66f, 0.99f, 1.32f, 1.65f, 1.98f, 2.31f, 2.90f, 2.97f, 3.3f},
			{-10, 0, 10, 20, 30, 40, 50, 60, 70, 80, 90}
		};
		Instance<Operation_LookupTable> _operation{&_image.config};
	};

	TEST_F(Operation_LookupTableTests, ConfigsAreCorrect)
	{
		ASSERT_EQ(&_image.xAxis[0], _image.config.XAxis());
		ASSERT_EQ(&_image.table[0], _image.config.Table<float>());
		ASSERT_EQ(-10, _image.config.Table<float>()[0]);
		ASSERT_TRUE(_image.config.Valid(sizeof(_image)));
		ASSERT_FALSE(_image.config.Valid(sizeof(_image) - sizeof(float)));
	}

	TEST_F(Operation_LookupTableTests, ReadsWideCellsAtWordAlignedOffsets)
	{
		alignas(8) struct
		{
			Instruction header;
			Operation_LookupTableConfig config;
			float axis[2];
			uint32_t padding;
			uint32_t cells[4];
		} image{{0, 36}, {2, DOUBLE, 0}, {0, 1}, 0, {}};
		const double values[] = {2.5, 5.0};
		std::memcpy(image.cells, values, sizeof(values));
		ASSERT_EQ(4u, reinterpret_cast<uintptr_t>(image.cells) % 8);
		ASSERT_TRUE(image.config.Valid(sizeof(image) - sizeof(Instruction)));
		Instance<Operation_LookupTable> operation{&image.config};
		EXPECT_DOUBLE_EQ(3.75, static_cast<double>(operation.Execute(0.5f)));
	}

	TEST_F(Operation_LookupTableTests, RejectsUnsortedAxis)
	{
		Image image = _image;
		image.xAxis[3] = -1;
		EXPECT_FALSE(image.config.Valid(sizeof(image)));
	}

	TEST_F(Operation_LookupTableTests, WhenGettingValueInTable_ThenCorrectValueIsReturned)
	{
		ASSERT_FLOAT_EQ(-10, static_cast<float>(_operation.Execute(0.0f)));

		ASSERT_FLOAT_EQ(20, static_cast<float>(_operation.Execute(0.99f)));

		ASSERT_NEAR(0, static_cast<float>(_operation.Execute(0.33f)), 0.001f);

		ASSERT_NEAR(60, static_cast<float>(_operation.Execute(2.31f)), 0.001f);

		ASSERT_NEAR(62.5, static_cast<float>(_operation.Execute(2.4575f)), 0.001f);

		ASSERT_NEAR(65, static_cast<float>(_operation.Execute(2.605f)), 0.001f);

		ASSERT_NEAR(67.5, static_cast<float>(_operation.Execute(2.7525f)), 0.001f);

		ASSERT_NEAR(70, static_cast<float>(_operation.Execute(2.90f)), 0.001f);

		ASSERT_NEAR(72.5, static_cast<float>(_operation.Execute(2.9175f)), 0.001f);

		ASSERT_NEAR(75, static_cast<float>(_operation.Execute(2.935f)), 0.001f);

		ASSERT_NEAR(77.5, static_cast<float>(_operation.Execute(2.9525f)), 0.001f);

		ASSERT_NEAR(80, static_cast<float>(_operation.Execute(2.97f)), 0.001f);

		ASSERT_NEAR(82.5, static_cast<float>(_operation.Execute(3.0525f)), 0.001f);

		ASSERT_NEAR(85, static_cast<float>(_operation.Execute(3.135f)), 0.001f);

		ASSERT_NEAR(87.5, static_cast<float>(_operation.Execute(3.2175f)), 0.001f);

		ASSERT_NEAR(-1.25f, static_cast<float>(_operation.Execute(0.28875f)), 0.001f);
	}

	TEST_F(Operation_LookupTableTests, WhenGettingValueAboveMaxValue_ThenCorrectValueIsReturned)
	{
		ASSERT_FLOAT_EQ(90, static_cast<float>(_operation.Execute(100.0f)));
	}

	TEST_F(Operation_LookupTableTests, WhenGettingValueBelowMinValue_ThenCorrectValueIsReturned)
	{
		ASSERT_FLOAT_EQ(-10, static_cast<float>(_operation.Execute(-1.0f)));
	}
}
