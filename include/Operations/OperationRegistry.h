#pragma once

#include "Operations/Binding.h"
#include "Operations/Operation_Package.h"
#include "Operations/Operation_Group.h"
#include "Operations/Operation_Condition.h"
#include "Operations/Operation_Copy.h"
#include "Operations/Operation_Derivative.h"
#include "Operations/Operation_Edge.h"
#include "Operations/Operation_ExponentialFilter.h"
#include "Operations/Operation_2AxisTable.h"
#include "Operations/Operation_FaultDetection.h"
#include "Operations/Operation_Hysteresis.h"
#include "Operations/Operation_Integrator.h"
#include "Operations/Operation_LookupTable.h"
#include "Operations/Operation_Math.h"
#include "Operations/Operation_PID.h"
#include "Operations/Operation_Polynomial.h"
#include "Operations/Operation_SampleWindow.h"
#include "Operations/Operation_SlewRate.h"
#include "Operations/Operation_StaticVariable.h"
#include "Operations/Operation_UnitConversion.h"
#include "Operations/Operation_WeightedDerivative.h"

namespace OperationArchitecture
{
    template<VariableMap *Variables, const Interpreter *Owner>
    inline constexpr auto CoreOperations = MakeOperations(
        Bind<Operation_Package<Variables, Owner>>(10000),
        Bind<Operation_Group<Owner>>(10001),
        Bind<Operation_2AxisTable>(10002),
        Bind<Operation_LookupTable>(10003),
        Bind<Operation_Polynomial>(10004),
        Bind<Operation_StaticVariable>(10005),
        Bind<Operation_FaultDetection>(10006),
        Bind<Operation_NotEqual>(10009),
        Bind<Operation_Add>(10010),
        Bind<Operation_Subtract>(10011),
        Bind<Operation_Multiply>(10012),
        Bind<Operation_Divide>(10013),
        Bind<Operation_And>(10014),
        Bind<Operation_Or>(10015),
        Bind<Operation_GreaterThan>(10016),
        Bind<Operation_LessThan>(10017),
        Bind<Operation_Equal>(10018),
        Bind<Operation_GreaterThanOrEqual>(10019),
        Bind<Operation_LessThanOrEqual>(10020),
        Bind<Operation_Not>(10021),
        Bind<Operation_UnitConversion>(10022),
        Bind<Operation_Condition<Owner>>(10023),
        Bind<Operation_SquareRoot>(10024),
        Bind<Operation_Hysteresis>(10025),
        Bind<Operation_SlewRate>(10026),
        Bind<Operation_Integrator>(10027),
        Bind<Operation_ExponentialFilter>(10028),
        Bind<Operation_Derivative>(10029),
        Bind<Operation_PID>(10030),
        Bind<Operation_WeightedDerivative>(10031),
        Bind<Operation_Select>(10032),
        Bind<Operation_Minimum>(10033),
        Bind<Operation_Maximum>(10034),
        Bind<Operation_Clamp>(10035),
        Bind<Operation_Absolute>(10036),
        Bind<Operation_IsFinite>(10037),
        Bind<Operation_RisingEdge>(10038),
        Bind<Operation_FallingEdge>(10039),
        Bind<Operation_MovingAverage>(10040),
        Bind<Operation_MovingMinimum>(10041),
        Bind<Operation_MovingMaximum>(10042),
        Bind<Operation_MaximumDelta>(10043),
        Bind<Operation_Modulo>(10045),
        Bind<Operation_Copy>(10046)
    );
}
