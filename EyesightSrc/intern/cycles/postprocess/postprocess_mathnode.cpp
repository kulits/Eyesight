

#include "postprocess/postprocess_mathnode.h"
#include "postprocess/postprocess_mathbaseoperation.h"
#include "postprocess/postprocess_postprocess.h"

CCL_NAMESPACE_BEGIN



NODE_DEFINE(PostprocessMathNode)
{
    NodeType* type = NodeType::add("pp_math", create, NodeType::POSTPROCESS) ;

    static NodeEnum type_enum;
    type_enum.insert("add", POSTPROCESS_MATH_ADD);
    type_enum.insert("subtract", POSTPROCESS_MATH_SUBTRACT);
    type_enum.insert("multiply", POSTPROCESS_MATH_MULTIPLY);
    type_enum.insert("divide", POSTPROCESS_MATH_DIVIDE);
    type_enum.insert("sine", POSTPROCESS_MATH_SINE);
    type_enum.insert("cosine", POSTPROCESS_MATH_COSINE);
    type_enum.insert("tangent", POSTPROCESS_MATH_TANGENT);
    type_enum.insert("arcsine", POSTPROCESS_MATH_ARCSINE);
    type_enum.insert("arccosine", POSTPROCESS_MATH_ARCCOSINE);
    type_enum.insert("arctangent", POSTPROCESS_MATH_ARCTANGENT);
    type_enum.insert("power", POSTPROCESS_MATH_POWER);
    type_enum.insert("logarithm", POSTPROCESS_MATH_LOGARITHM);
    type_enum.insert("minimum", POSTPROCESS_MATH_MINIMUM);
    type_enum.insert("maximum", POSTPROCESS_MATH_MAXIMUM);
    type_enum.insert("round", POSTPROCESS_MATH_ROUND);
    type_enum.insert("less_than", POSTPROCESS_MATH_LESS_THAN);
    type_enum.insert("greater_than", POSTPROCESS_MATH_GREATER_THAN);
    type_enum.insert("modulo", POSTPROCESS_MATH_MODULO);
    type_enum.insert("absolute", POSTPROCESS_MATH_ABSOLUTE);
//{{ robobeg: 2018-07-16	
	type_enum.insert("floor", POSTPROCESS_MATH_FLOOR);
	type_enum.insert("ceil", POSTPROCESS_MATH_CEIL);
	type_enum.insert("arctan2", POSTPROCESS_MATH_ARCTAN2);	
	type_enum.insert("fract", POSTPROCESS_MATH_FRACT);
	type_enum.insert("sqrt", POSTPROCESS_MATH_SQRT);	
//}} robobeg: 2018-07-16		
    SOCKET_ENUM(operation, "Operation", type_enum, POSTPROCESS_MATH_ADD);

    SOCKET_BOOLEAN(use_clamp, "UseClamp", false);

    SOCKET_IN_FLOAT(value1, "Value1", 0.0f);
    SOCKET_IN_FLOAT(value2, "Value2", 0.0f);

    SOCKET_OUT_FLOAT(value, "Value");
    return type;
}

PostprocessMathNode::PostprocessMathNode()
    : PostprocessNode(node_type)
{
    operation = POSTPROCESS_MATH_ADD;
    use_clamp = false;
    value1 = 0.f;
    value2 = 0.f;
}


void PostprocessMathNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{
	MathBaseOperation *_operation = NULL;
	
//	switch (this->getbNode()->custom1) 
    switch (operation)
    {
		case POSTPROCESS_MATH_ADD:
			_operation = new MathAddOperation();
			break;
        case POSTPROCESS_MATH_SUBTRACT:
			_operation = new MathSubtractOperation();
			break;
        case POSTPROCESS_MATH_MULTIPLY:
			_operation = new MathMultiplyOperation();
			break;
		case POSTPROCESS_MATH_DIVIDE:
			_operation = new MathDivideOperation();
			break;
		case POSTPROCESS_MATH_SINE:
			_operation = new MathSineOperation();
			break;
		case POSTPROCESS_MATH_COSINE:
			_operation = new MathCosineOperation();
			break;
        case POSTPROCESS_MATH_TANGENT:
			_operation = new MathTangentOperation();
			break;
        case POSTPROCESS_MATH_ARCSINE:
			_operation = new MathArcSineOperation();
			break;
        case POSTPROCESS_MATH_ARCCOSINE:
			_operation = new MathArcCosineOperation();
			break;
        case POSTPROCESS_MATH_ARCTANGENT:
			_operation = new MathArcTangentOperation();
			break;
        case POSTPROCESS_MATH_POWER:
			_operation = new MathPowerOperation();
			break;
        case POSTPROCESS_MATH_LOGARITHM:
			_operation = new MathLogarithmOperation();
			break;
        case POSTPROCESS_MATH_MINIMUM:
			_operation = new MathMinimumOperation();
			break;
        case POSTPROCESS_MATH_MAXIMUM:
			_operation = new MathMaximumOperation();
			break;
		case POSTPROCESS_MATH_ROUND:
			_operation = new MathRoundOperation();
			break;
        case POSTPROCESS_MATH_LESS_THAN:
			_operation = new MathLessThanOperation();
			break;
        case POSTPROCESS_MATH_GREATER_THAN:
			_operation = new MathGreaterThanOperation();
			break;
        case POSTPROCESS_MATH_MODULO:
			_operation = new MathModuloOperation();
			break;
        case POSTPROCESS_MATH_ABSOLUTE:
			_operation = new MathAbsoluteOperation();
			break;
//{{ robobeg: 2018-07-16			
		case POSTPROCESS_MATH_FLOOR:
			_operation = new MathFloorOperation();
			break;
		case POSTPROCESS_MATH_CEIL:
			_operation = new MathCeilOperation();
			break;
		case POSTPROCESS_MATH_FRACT:
			_operation = new MathFractOperation();
			break;
		case POSTPROCESS_MATH_SQRT:
			_operation = new MathSqrtOperation();
			break;		
//}} robobeg: 2018-07-16					
	}
	
	if (_operation) 
    {
		//bool useClamp = getbNode()->custom2;
        _operation->setUseClamp(use_clamp);
		converter.addOperation(_operation);
		
		converter.mapInputSocket(getInputSocket(0), _operation->getInputSocket(0));
		converter.mapInputSocket(getInputSocket(1), _operation->getInputSocket(1));
		converter.mapOutputSocket(getOutputSocket(0), _operation->getOutputSocket());
	}
}

CCL_NAMESPACE_END

