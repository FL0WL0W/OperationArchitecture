#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "Variable.h"
using namespace testing;
using namespace OperationArchitecture;

namespace UnitTests
{
	TEST(VariableTests, WhenCreating_ThenCorrectTypeChosen)
	{
		ASSERT_EQ(Variable(static_cast<uint8_t>(0)).Type, UINT8);
		ASSERT_EQ(Variable(static_cast<uint16_t>(0)).Type, UINT16);
		ASSERT_EQ(Variable(static_cast<uint32_t>(0)).Type, UINT32);
		ASSERT_EQ(Variable(static_cast<uint64_t>(0)).Type, UINT64);
		ASSERT_EQ(Variable(static_cast<int8_t>(0)).Type, INT8);
		ASSERT_EQ(Variable(static_cast<int16_t>(0)).Type, INT16);
		ASSERT_EQ(Variable(static_cast<int32_t>(0)).Type, INT32);
		ASSERT_EQ(Variable(static_cast<int64_t>(0)).Type, INT64);
		ASSERT_EQ(Variable(static_cast<float>(0)).Type, FLOAT);
		ASSERT_EQ(Variable(static_cast<double>(0)).Type, DOUBLE);

		struct other 
		{
			uint8_t test[VARIABLE_VALUE_SIZE-1];
		} __attribute__((packed)); 
		other testOther;

		ASSERT_EQ(Variable(testOther).Type, OTHER);

		struct bigother 
		{
			uint8_t test[VARIABLE_VALUE_SIZE];
		};
		bigother testBigOther = {};

		ASSERT_EQ(Variable(testBigOther).Type, BIGOTHER);
		ASSERT_EQ(Variable(&testBigOther).Type, POINTER);
	}
	TEST(VariableTests, WhenGettingSize_ThenCorrectSizeReturned)
	{
		ASSERT_EQ(Variable(static_cast<uint8_t>(0)).Size(), sizeof(uint8_t));
		ASSERT_EQ(Variable(static_cast<uint16_t>(0)).Size(), sizeof(uint16_t));
		ASSERT_EQ(Variable(static_cast<uint32_t>(0)).Size(), sizeof(uint32_t));
		ASSERT_EQ(Variable(static_cast<uint64_t>(0)).Size(), sizeof(uint64_t));
		ASSERT_EQ(Variable(static_cast<int8_t>(0)).Size(), sizeof(int8_t));
		ASSERT_EQ(Variable(static_cast<int16_t>(0)).Size(), sizeof(int16_t));
		ASSERT_EQ(Variable(static_cast<int32_t>(0)).Size(), sizeof(int32_t));
		ASSERT_EQ(Variable(static_cast<int64_t>(0)).Size(), sizeof(int64_t));
		ASSERT_EQ(Variable(static_cast<float>(0)).Size(), sizeof(float));
		ASSERT_EQ(Variable(static_cast<double>(0)).Size(), sizeof(double));

		struct other 
		{
			uint8_t test[VARIABLE_VALUE_SIZE-5];
		} __attribute__((packed)); 
		other testOther;

		ASSERT_EQ(Variable(testOther).Size(), VARIABLE_VALUE_SIZE-5);

		struct bigother 
		{
			uint8_t test[VARIABLE_VALUE_SIZE+1];
		};
		bigother testBigOther = {};

		ASSERT_EQ(Variable(testBigOther).Size(), sizeof(testBigOther));
		ASSERT_EQ(Variable(&testBigOther).Size(), sizeof(testBigOther));
	}
	TEST(VariableTests, WhenCasting_ThenCorrectValueReturned)
	{
		ASSERT_EQ(							 Variable(static_cast<uint8_t>(10)).Type, 	UINT8	);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<uint8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<uint8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<uint8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<uint8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<uint8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<uint8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<uint8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<uint8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<float		>	(Variable(static_cast<uint8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<double	>	(Variable(static_cast<uint8_t>(10))), 		10		);
		ASSERT_EQ(							 Variable(static_cast<uint16_t>(10)).Type, 	UINT16	);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<uint16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<uint16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<uint16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<uint16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<uint16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<uint16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<uint16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<uint16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<float		>	(Variable(static_cast<uint16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<double	>	(Variable(static_cast<uint16_t>(10))), 		10		);
		ASSERT_EQ(							 Variable(static_cast<uint32_t>(10)).Type, 	UINT32	);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<uint32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<uint32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<uint32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<uint32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<uint32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<uint32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<uint32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<uint32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<float		>	(Variable(static_cast<uint32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<double	>	(Variable(static_cast<uint32_t>(10))), 		10		);
		ASSERT_EQ(							 Variable(static_cast<uint64_t>(10)).Type, 	UINT64	);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<uint64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<uint64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<uint64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<uint64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<uint64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<uint64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<uint64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<uint64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<float		>	(Variable(static_cast<uint64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<double	>	(Variable(static_cast<uint64_t>(10))), 		10		);
		ASSERT_EQ(							 Variable(static_cast<int8_t>(10)).Type, 	INT8	);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<int8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<int8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<int8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<int8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<int8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<int8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<int8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<int8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<float		>	(Variable(static_cast<int8_t>(10))), 		10		);
		ASSERT_EQ(static_cast<double	>	(Variable(static_cast<int8_t>(10))), 		10		);
		ASSERT_EQ(							 Variable(static_cast<int16_t>(10)).Type, 	INT16	);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<int16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<int16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<int16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<int16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<int16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<int16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<int16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<int16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<float		>	(Variable(static_cast<int16_t>(10))), 		10		);
		ASSERT_EQ(static_cast<double	>	(Variable(static_cast<int16_t>(10))), 		10		);
		ASSERT_EQ(							 Variable(static_cast<int32_t>(10)).Type, 	INT32	);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<int32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<int32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<int32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<int32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<int32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<int32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<int32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<int32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<float		>	(Variable(static_cast<int32_t>(10))), 		10		);
		ASSERT_EQ(static_cast<double	>	(Variable(static_cast<int32_t>(10))), 		10		);
		ASSERT_EQ(							 Variable(static_cast<int64_t>(10)).Type, 	INT64	);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<int64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<int64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<int64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<int64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<int64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<int64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<int64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<int64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<float		>	(Variable(static_cast<int64_t>(10))), 		10		);
		ASSERT_EQ(static_cast<double	>	(Variable(static_cast<int64_t>(10))), 		10		);
		ASSERT_EQ(							 Variable(static_cast<float>(10.5f)).Type, 	FLOAT	);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<float>(10.5f))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<float>(10.5f))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<float>(10.5f))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<float>(10.5f))), 		10		);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<float>(10.5f))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<float>(10.5f))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<float>(10.5f))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<float>(10.5f))), 		10		);
		ASSERT_EQ(static_cast<float		>	(Variable(static_cast<float>(10.5f))), 		10.5f	);
		ASSERT_EQ(static_cast<double	>	(Variable(static_cast<float>(10.5f))), 		10.5	);
		ASSERT_EQ(							 Variable(static_cast<double>(10.5)).Type, 	DOUBLE	);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<double>(10.5))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<double>(10.5))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<double>(10.5))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<double>(10.5))), 		10		);
		ASSERT_EQ(static_cast<uint8_t	>	(Variable(static_cast<double>(10.5))), 		10		);
		ASSERT_EQ(static_cast<uint16_t	>	(Variable(static_cast<double>(10.5))), 		10		);
		ASSERT_EQ(static_cast<uint32_t	>	(Variable(static_cast<double>(10.5))), 		10		);
		ASSERT_EQ(static_cast<uint64_t	>	(Variable(static_cast<double>(10.5))), 		10		);
		ASSERT_EQ(static_cast<float		>	(Variable(static_cast<double>(10.5))), 		10.5f	);
		ASSERT_EQ(static_cast<double	>	(Variable(static_cast<double>(10.5))), 		10.5		);

		struct other 
		{
			uint8_t test[VARIABLE_VALUE_SIZE-1];
		} __attribute__((packed)); 
		other testOther;
		testOther.test[VARIABLE_VALUE_SIZE-2] = 25;

		ASSERT_EQ(static_cast<other> (Variable(testOther)).test[VARIABLE_VALUE_SIZE-2], 25);
		ASSERT_EQ(static_cast<other*>(Variable(testOther))->test[VARIABLE_VALUE_SIZE-2], 25);

		struct bigother 
		{
			uint8_t test[VARIABLE_VALUE_SIZE];
		};
		bigother testBigOther;
		testBigOther.test[VARIABLE_VALUE_SIZE-1] = 28;

		ASSERT_EQ(static_cast<bigother> (Variable(testBigOther)).  test[VARIABLE_VALUE_SIZE-1], 28);
		ASSERT_EQ(static_cast<bigother*>(Variable(testBigOther))-> test[VARIABLE_VALUE_SIZE-1], 28);
		ASSERT_EQ(static_cast<bigother> (Variable(&testBigOther)). test[VARIABLE_VALUE_SIZE-1], 28);
		ASSERT_EQ(static_cast<bigother*>(Variable(&testBigOther))->test[VARIABLE_VALUE_SIZE-1], 28);
	}

	TEST(VariableTests, WhenAdding_ThenCorrectValueReturned)
	{
		Variable result;
		
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<uint8_t>(10));
		ASSERT_EQ(result.Type, UINT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<uint16_t>(10));
		ASSERT_EQ(result.Type, UINT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<uint32_t>(10));
		ASSERT_EQ(result.Type, UINT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<uint64_t>(10));
		ASSERT_EQ(result.Type, UINT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<int8_t>(10));
		ASSERT_EQ(result.Type, UINT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<int16_t>(10));
		ASSERT_EQ(result.Type, UINT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<int32_t>(10));
		ASSERT_EQ(result.Type, UINT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<int64_t>(10));
		ASSERT_EQ(result.Type, UINT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<int8_t>(-20));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<int16_t>(-20));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<int32_t>(-20));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<int64_t>(-20));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<int64_t>(-139));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-129));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<int64_t>(-32779));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-32769));
		result = Variable(static_cast<uint8_t>(10)) + Variable(-static_cast<int64_t>(2147483659));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-static_cast<int64_t>(2147483649)));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<uint8_t>(250));
		ASSERT_EQ(result.Type, UINT16);
		ASSERT_EQ(result, Variable(260));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<uint16_t>(65534));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(65544));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<uint32_t>(4294967294));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(4294967304));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<float>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint8_t>(10)) + Variable(static_cast<double>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<uint8_t>(10));
		ASSERT_EQ(result.Type, UINT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<uint16_t>(10));
		ASSERT_EQ(result.Type, UINT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<uint32_t>(10));
		ASSERT_EQ(result.Type, UINT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<uint64_t>(10));
		ASSERT_EQ(result.Type, UINT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<int8_t>(10));
		ASSERT_EQ(result.Type, UINT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<int16_t>(10));
		ASSERT_EQ(result.Type, UINT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<int32_t>(10));
		ASSERT_EQ(result.Type, UINT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<int64_t>(10));
		ASSERT_EQ(result.Type, UINT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<int8_t>(-20));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<int16_t>(-20));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<int32_t>(-20));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<int64_t>(-20));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<int64_t>(-139));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-129));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<int64_t>(-32779));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-32769));
		result = Variable(static_cast<uint16_t>(10)) + Variable(-static_cast<int64_t>(2147483659));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-static_cast<int64_t>(2147483649)));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<uint8_t>(250));
		ASSERT_EQ(result.Type, UINT16);
		ASSERT_EQ(result, Variable(260));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<uint16_t>(65534));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(65544));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<uint32_t>(4294967294));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(4294967304));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<float>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint16_t>(10)) + Variable(static_cast<double>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<uint8_t>(10));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<uint16_t>(10));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<uint32_t>(10));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<uint64_t>(10));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<int8_t>(10));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<int16_t>(10));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<int32_t>(10));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<int64_t>(10));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<int8_t>(-20));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<int16_t>(-20));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<int32_t>(-20));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<int64_t>(-20));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<int64_t>(-139));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-129));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<int64_t>(-32779));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-32769));
		result = Variable(static_cast<uint32_t>(10)) + Variable(-static_cast<int64_t>(2147483659));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-static_cast<int64_t>(2147483649)));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<uint8_t>(250));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(260));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<uint16_t>(65534));
		ASSERT_EQ(result.Type, UINT32);
		ASSERT_EQ(result, Variable(65544));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<uint32_t>(4294967294));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(4294967304));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<float>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint32_t>(10)) + Variable(static_cast<double>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<uint8_t>(10));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<uint16_t>(10));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<uint32_t>(10));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<uint64_t>(10));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<int8_t>(10));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<int16_t>(10));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<int32_t>(10));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<int64_t>(10));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<int8_t>(-20));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<int16_t>(-20));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<int32_t>(-20));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<int64_t>(-20));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<int64_t>(-139));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-129));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<int64_t>(-32779));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-32769));
		result = Variable(static_cast<uint64_t>(10)) + Variable(-static_cast<int64_t>(2147483659));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-static_cast<int64_t>(2147483649)));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<uint8_t>(250));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(260));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<uint16_t>(65534));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(65544));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<uint32_t>(4294967294));
		ASSERT_EQ(result.Type, UINT64);
		ASSERT_EQ(result, Variable(4294967304));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<float>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<uint64_t>(10)) + Variable(static_cast<double>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<uint8_t>(10));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<uint16_t>(10));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<uint32_t>(10));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<uint64_t>(10));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<int8_t>(10));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<int16_t>(10));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<int32_t>(10));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<int64_t>(10));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<int8_t>(-20));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<int16_t>(-20));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<int32_t>(-20));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<int64_t>(-20));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<int64_t>(-139));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-129));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<int64_t>(-32779));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-32769));
		result = Variable(static_cast<int8_t>(10)) + Variable(-static_cast<int64_t>(2147483659));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-static_cast<int64_t>(2147483649)));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<uint8_t>(128));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(138));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<uint16_t>(32768));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(32778));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<uint32_t>(2147483648));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(2147483658));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<float>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int8_t>(10)) + Variable(static_cast<double>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<uint8_t>(10));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<uint16_t>(10));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<uint32_t>(10));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<uint64_t>(10));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<int8_t>(10));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<int16_t>(10));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<int32_t>(10));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<int64_t>(10));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<int8_t>(-20));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<int16_t>(-20));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<int32_t>(-20));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<int64_t>(-20));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<int64_t>(-139));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-129));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<int64_t>(-32779));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-32769));
		result = Variable(static_cast<int16_t>(10)) + Variable(-static_cast<int64_t>(2147483659));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-static_cast<int64_t>(2147483649)));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<uint8_t>(128));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(138));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<uint16_t>(32768));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(32778));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<uint32_t>(2147483648));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(2147483658));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<float>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int16_t>(10)) + Variable(static_cast<double>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<uint8_t>(10));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<uint16_t>(10));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<uint32_t>(10));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<uint64_t>(10));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<int8_t>(10));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<int16_t>(10));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<int32_t>(10));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<int64_t>(10));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<int8_t>(-20));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<int16_t>(-20));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<int32_t>(-20));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<int64_t>(-20));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<int64_t>(-139));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-129));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<int64_t>(-32779));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(-32769));
		result = Variable(static_cast<int32_t>(10)) + Variable(-static_cast<int64_t>(2147483659));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-static_cast<int64_t>(2147483649)));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<uint8_t>(128));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(138));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<uint16_t>(32768));
		ASSERT_EQ(result.Type, INT32);
		ASSERT_EQ(result, Variable(32778));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<uint32_t>(2147483648));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(2147483658));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<float>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int32_t>(10)) + Variable(static_cast<double>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<uint8_t>(10));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<uint16_t>(10));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<uint32_t>(10));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<uint64_t>(10));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<int8_t>(10));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<int16_t>(10));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<int32_t>(10));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<int64_t>(10));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<int8_t>(-20));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<int16_t>(-20));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<int32_t>(-20));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<int64_t>(-20));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-10));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<int64_t>(-139));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-129));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<int64_t>(-32779));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-32769));
		result = Variable(static_cast<int64_t>(10)) + Variable(-static_cast<int64_t>(2147483659));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(-static_cast<int64_t>(2147483649)));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<uint8_t>(128));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(138));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<uint16_t>(32768));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(32778));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<uint32_t>(2147483648));
		ASSERT_EQ(result.Type, INT64);
		ASSERT_EQ(result, Variable(2147483658));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<float>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<int64_t>(10)) + Variable(static_cast<double>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		
		result = Variable(static_cast<float>(10)) + Variable(static_cast<uint8_t>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<float>(10)) + Variable(static_cast<uint16_t>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<float>(10)) + Variable(static_cast<uint32_t>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<float>(10)) + Variable(static_cast<uint64_t>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<float>(10)) + Variable(static_cast<int8_t>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<float>(10)) + Variable(static_cast<int16_t>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<float>(10)) + Variable(static_cast<int32_t>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<float>(10)) + Variable(static_cast<int64_t>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<float>(10)) + Variable(static_cast<float>(10));
		ASSERT_EQ(result.Type, FLOAT);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<float>(10)) + Variable(static_cast<double>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		
		result = Variable(static_cast<double>(10)) + Variable(static_cast<uint8_t>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<double>(10)) + Variable(static_cast<uint16_t>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<double>(10)) + Variable(static_cast<uint32_t>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<double>(10)) + Variable(static_cast<uint64_t>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<double>(10)) + Variable(static_cast<int8_t>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<double>(10)) + Variable(static_cast<int16_t>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<double>(10)) + Variable(static_cast<int32_t>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<double>(10)) + Variable(static_cast<int64_t>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<double>(10)) + Variable(static_cast<float>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
		result = Variable(static_cast<float>(10)) + Variable(static_cast<double>(10));
		ASSERT_EQ(result.Type, DOUBLE);
		ASSERT_EQ(result, Variable(20));
	}

	TEST(VariableTests, WhenSubtacting_ThenCorrectValueReturned)
	{
		Variable result;
		
		result = Variable(static_cast<uint8_t>(10)) - Variable(static_cast<uint8_t>(5));
		ASSERT_EQ(result.Type, UINT8);
		ASSERT_EQ(result, Variable(5));

		result = Variable(static_cast<uint8_t>(10)) - Variable(static_cast<uint8_t>(15));
		ASSERT_EQ(result.Type, INT8);
		ASSERT_EQ(result, Variable(-5));
	}

	TEST(VariableTests, WhenMultiplying_ThenCorrectValueReturned)
	{
		Variable result;
		
		result = Variable(static_cast<uint8_t>(10)) * Variable(static_cast<uint8_t>(5));
		ASSERT_EQ(result.Type, UINT8);
		ASSERT_EQ(result, Variable(50));

		result = Variable(static_cast<uint8_t>(10)) * Variable(static_cast<int8_t>(-15));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-150));
	}

	TEST(VariableTests, WhenDividing_ThenCorrectValueReturned)
	{
		Variable result;
		
		result = Variable(static_cast<uint8_t>(10)) / Variable(static_cast<uint8_t>(5));
		ASSERT_EQ(result.Type, UINT8);
		ASSERT_EQ(result, Variable(2));

		result = Variable(static_cast<uint16_t>(150)) / Variable(static_cast<int8_t>(-15));
		ASSERT_EQ(result.Type, INT16);
		ASSERT_EQ(result, Variable(-10));
	}

	TEST(VariableTests, MixedArithmeticCanReuseAnInput)
	{
		Variable squirts = int8_t{2};
		squirts = squirts - Variable(true);
		ASSERT_EQ(squirts.Type, INT8);
		EXPECT_EQ(squirts.INT8Value, 1);
		squirts = squirts - Variable(false);
		ASSERT_EQ(squirts.Type, INT8);
		EXPECT_EQ(squirts.INT8Value, 1);

		Variable value = 3.5f;
		value = Variable(uint8_t{1}) + value;
		ASSERT_EQ(value.Type, FLOAT);
		EXPECT_FLOAT_EQ(value.FLOATValue, 4.5f);
	}

	TEST(VariableTests, IntegerResultsPreserveUnsignedRange)
	{
		const uint64_t high = uint64_t{1} << 63;
		const Variable sum = Variable(int64_t{INT64_MAX}) + Variable(uint8_t{1});
		ASSERT_EQ(sum.Type, UINT64);
		EXPECT_EQ(sum.UINT64Value, high);

		const Variable difference = Variable(high + 1) - Variable(true);
		ASSERT_EQ(difference.Type, UINT64);
		EXPECT_EQ(difference.UINT64Value, high);

		const Variable product = Variable(uint32_t{UINT32_MAX}) * Variable(uint32_t{UINT32_MAX});
		ASSERT_EQ(product.Type, UINT64);
		EXPECT_EQ(product.UINT64Value, uint64_t{UINT32_MAX} * UINT32_MAX);

		const Variable quotient = Variable(high) / Variable(uint8_t{1});
		ASSERT_EQ(quotient.Type, UINT64);
		EXPECT_EQ(quotient.UINT64Value, high);

		const Variable zero = Variable(high) / Variable(uint8_t{0});
		ASSERT_EQ(zero.Type, BOOLEAN);
		EXPECT_FALSE(zero.BOOLEANValue);
	}

	TEST(VariableTests, DivisionKeepsLargeUnsignedDividends)
	{
		const Variable maximum = uint64_t{UINT64_MAX};
		const Variable half = maximum / Variable(uint8_t{2});
		ASSERT_EQ(half.Type, UINT64);
		EXPECT_EQ(half.UINT64Value, uint64_t{INT64_MAX});

		const Variable high = uint64_t{1} << 63;
		const Variable third = high / Variable(int32_t{3});
		ASSERT_EQ(third.Type, UINT64);
		EXPECT_EQ(third.UINT64Value, (uint64_t{1} << 63) / 3);

		const Variable ratio = maximum / high;
		ASSERT_EQ(ratio.Type, UINT64);
		EXPECT_EQ(ratio.UINT64Value, 1);
	}

	TEST(VariableTests, WhenImplicitConversion_ThenCorrectValueReturned)
	{
		Variable test = static_cast<uint8_t>(10);
		uint8_t uint8test = test;
		ASSERT_EQ(uint8test, 10);

		test = static_cast<double>(10.5);
		double doubletest = test;
		ASSERT_FLOAT_EQ(doubletest, 10.5);
		uint8test = test;
		ASSERT_EQ(uint8test, 10);
	}

	TEST(VariableTests, AssigningScalarsReleasesBigOtherStorage)
	{
		struct BigValue
		{
			uint8_t bytes[VARIABLE_VALUE_SIZE + 1];
		};
		Variable variable;
		auto check = [&](auto value, VariableType type) {
			variable = BigValue{};
			ASSERT_EQ(variable.Type, BIGOTHER);
			// LeakSanitizer checks that this assignment releases the old buffer.
			variable = value;
			EXPECT_EQ(variable.Type, type);
			EXPECT_EQ(static_cast<decltype(value)>(variable), value);
		};
		check(uint8_t{1}, UINT8);
		check(uint16_t{2}, UINT16);
		check(uint32_t{3}, UINT32);
		check(uint64_t{4}, UINT64);
		check(int8_t{-1}, INT8);
		check(int16_t{-2}, INT16);
		check(int32_t{-3}, INT32);
		check(int64_t{-4}, INT64);
		check(1.5f, FLOAT);
		check(2.5, DOUBLE);
		check(true, BOOLEAN);
	}

	TEST(VariableTests, BigOtherCopyOwnsIndependentStorage)
	{
		struct BigValue
		{
			uint8_t bytes[VARIABLE_VALUE_SIZE + 1];
		};
		BigValue value = {};
		value.bytes[0] = 0x12;

		Variable original(value);
		Variable copy(original);
		ASSERT_EQ(copy.Type, BIGOTHER);
		EXPECT_NE(copy.POINTERValue, original.POINTERValue);
		EXPECT_EQ(std::memcmp(copy.POINTERValue, original.POINTERValue, sizeof(value)), 0);

		static_cast<BigValue *>(original.POINTERValue)->bytes[0] = 0x34;
		EXPECT_EQ(static_cast<const BigValue *>(copy.POINTERValue)->bytes[0], 0x12);
	}

	TEST(VariableTests, BigOtherMoveTransfersStorage)
	{
		struct BigValue
		{
			uint8_t bytes[VARIABLE_VALUE_SIZE + 1];
		};
		BigValue value = {};
		Variable original(value);
		void *storage = original.POINTERValue;

		Variable moved(static_cast<Variable &&>(original));
		EXPECT_EQ(moved.Type, BIGOTHER);
		EXPECT_EQ(moved.POINTERValue, storage);
		EXPECT_EQ(original.Type, VOID);

		Variable assigned(value);
		assigned = static_cast<Variable &&>(moved);
		EXPECT_EQ(assigned.Type, BIGOTHER);
		EXPECT_EQ(assigned.POINTERValue, storage);
		EXPECT_EQ(moved.Type, VOID);
		for (const auto byte : moved.ValueArray)
			EXPECT_EQ(byte, 0);
	}
}
