

#ifndef __POSTPROCESS_DEFINES_H__
#define __POSTPROCESS_DEFINES_H__


#include "graph/node_type.h"

CCL_NAMESPACE_BEGIN

class Pass;

extern int postprocess_get_render_layer_width();
extern int postprocess_get_render_layer_height();
extern const float* postprocess_find_render_layer_pass(const char*, const char*, const char* pPassName);
extern void   postprocess_write_postprocessed_result(int width, int height, const float* data, const float* depth);
extern void postprocess_query_render_layer_pass_info(Pass& pass, const char*, const char*, const char* pPassName);



/**
 * @brief possible data types for sockets
 * @ingroup Model
 */
enum SocketDataCategory 
{
//{{ robobeg : 2017-10-29
    COM_DT_UNKNOWN = 0,
//}} robobeg : 2017-10-29
	/** @brief Value data type */
	COM_DT_VALUE   = 1,
	/** @brief Vector data type */
	COM_DT_VECTOR  = 2,
	/** @brief Color data type */
	COM_DT_COLOR   = 4
};

enum PixelSampler {
    COM_PS_NEAREST = 0,
    COM_PS_BILINEAR = 1,
    COM_PS_BICUBIC = 2
};


/* blur node */
enum ENodeBlurAspectType
{
    CMP_NODE_BLUR_ASPECT_NONE = 0,
    CMP_NODE_BLUR_ASPECT_Y = 1,
    CMP_NODE_BLUR_ASPECT_X = 2,
};

/* toolsettings->prop_mode (proportional falloff) */
//enum EProportionalFalloffType
//{
//    PROP_SMOOTH = 0,
//    PROP_SPHERE = 1,
//    PROP_ROOT = 2,
//    PROP_SHARP = 3,
//    PROP_LIN = 4,
//    PROP_CONST = 5,
//    PROP_RANDOM = 6,
//    PROP_INVSQUARE = 7,
//    PROP_MODE_MAX = 8,
//};
/* toolsettings->prop_mode (proportional falloff) */
#define PROP_SMOOTH            0
#define PROP_SPHERE            1
#define PROP_ROOT              2
#define PROP_SHARP             3
#define PROP_LIN               4
#define PROP_CONST             5
#define PROP_RANDOM            6
#define PROP_INVSQUARE         7
#define PROP_MODE_MAX          8

/* filtertype */
enum EFilterType
{
    CMP_FILT_SOFT	=	0,
    CMP_FILT_SHARP=		1,
    CMP_FILT_LAPLACE=	2,
    CMP_FILT_SOBEL=		3,
    CMP_FILT_PREWITT=	4,
    CMP_FILT_KIRSCH=		5,
    CMP_FILT_SHADOW	=	6,
};


enum ERFilterType
{
    R_FILTER_BOX = 0,
    R_FILTER_TENT = 1,
    R_FILTER_QUAD = 2,
    R_FILTER_CUBIC = 3,
    R_FILTER_CATROM = 4,
    R_FILTER_GAUSS = 5,
    R_FILTER_MITCH = 6,
    R_FILTER_FAST_GAUSS = 7 /* note, this is only used for nodes at the moment */
};


/* data structs, for node->storage */
enum EMastkType
{
    CMP_NODE_MASKTYPE_ADD = 0,
    CMP_NODE_MASKTYPE_SUBTRACT = 1,
    CMP_NODE_MASKTYPE_MULTIPLY = 2,
    CMP_NODE_MASKTYPE_NOT = 3
};


/* wrapping */
enum EWrapType
{
    CMP_NODE_WRAP_NONE=		0,
    CMP_NODE_WRAP_X		=	1,
    CMP_NODE_WRAP_Y		=	2,
    CMP_NODE_WRAP_XY	=	3,
};

enum EChannelRGB
{
    CHANNEL_RGB_R = 1,
    CHANNEL_RGB_G = 2,
    CHANNEL_RGB_B = 3,
};

enum EChannelLimitAlgorithm
{
    CHANNEL_LIMIT_SINGLE = 0,
    CHANNEL_LIMIT_MAX = 1,
};

enum EYCCModeType
{
    YCC_MODE_ITUBT601 = 0,
    YCC_MODE_ITUBT709 = 1,
    YCC_MODE_JFIF = 2,
};



//enum EPropportionalFalloffMode
//{
//    PROP_SMOOTH =           0,
//    PROP_SPHERE  =          1,
//    PROP_ROOT     =         2,
//    PROP_SHARP     =        3,
//    PROP_LIN        =       4,
//    PROP_CONST       =      5,
//    PROP_RANDOM       =     6,
//    PROP_INVSQUARE     =    7,
//    PROP_MODE_MAX       =   8
//};



struct NodeTwoFloats {
    float x, y;
};

struct NodeMask
{
    EMastkType  mask_type;
    float x;
    float y;
    float rotation;
    float height;
    float width;
};


struct NodeChroma
{
    float t1, t2, t3;
    float fsize, fstrength, falpha;
    float key[4];
    short algorithm, channel;

    NodeChroma()
    {
        t1 = t2 = t3 = 0.f;
        fsize = fstrength = falpha = 0.f;
        key[0] = key[1] = key[2] = key[3] = 0.f;
        algorithm = channel = 0;
    }
};

struct NodeBlurData 
{
    short sizex, sizey;
    short samples, maxspeed, minspeed, relative, aspect;
    short curved;
    float fac, percentx, percenty;
    short filtertype;
    char bokeh, gamma;
    int image_in_width, image_in_height; /* needed for absolute/relative conversions */

    NodeBlurData()
    {
        memset(this, 0, sizeof(*this));
    }
};


inline SocketDataCategory  convert_SocketType_to_SocketDataCategory(SocketType::Type eSockType)
{
    switch (eSockType)
    {
    case SocketType::BOOLEAN:
    case SocketType::FLOAT:
    case SocketType::INT:
    case SocketType::UINT:
    case SocketType::ENUM:
        return COM_DT_VALUE;

    case SocketType::COLOR:
    case SocketType::COLOR4:
        return COM_DT_COLOR;

    case SocketType::VECTOR:
    case SocketType::POINT:
    case SocketType::NORMAL:
    case SocketType::POINT2:
        return COM_DT_VECTOR;

    default:
        return COM_DT_UNKNOWN;
    };
}


typedef enum PostprocessMix {
    POSTPROCESS_MIX_BLEND = 0,
    POSTPROCESS_MIX_ADD,
    POSTPROCESS_MIX_MUL,
    POSTPROCESS_MIX_SUB,
    POSTPROCESS_MIX_SCREEN,
    POSTPROCESS_MIX_DIV,
    POSTPROCESS_MIX_DIFF,
    POSTPROCESS_MIX_DARK,
    POSTPROCESS_MIX_LIGHT,
    POSTPROCESS_MIX_OVERLAY,
    POSTPROCESS_MIX_DODGE,
    POSTPROCESS_MIX_BURN,
    POSTPROCESS_MIX_HUE,
    POSTPROCESS_MIX_SAT,
    POSTPROCESS_MIX_VAL,
    POSTPROCESS_MIX_COLOR,
    POSTPROCESS_MIX_SOFT,
    POSTPROCESS_MIX_LINEAR,
} PostprocessMix;


typedef enum PostprocessMath {
    POSTPROCESS_MATH_ADD,
    POSTPROCESS_MATH_SUBTRACT,
    POSTPROCESS_MATH_MULTIPLY,
    POSTPROCESS_MATH_DIVIDE,
    POSTPROCESS_MATH_SINE,
    POSTPROCESS_MATH_COSINE,
    POSTPROCESS_MATH_TANGENT,
    POSTPROCESS_MATH_ARCSINE,
    POSTPROCESS_MATH_ARCCOSINE,
    POSTPROCESS_MATH_ARCTANGENT,
    POSTPROCESS_MATH_POWER,
    POSTPROCESS_MATH_LOGARITHM,
    POSTPROCESS_MATH_MINIMUM,
    POSTPROCESS_MATH_MAXIMUM,
    POSTPROCESS_MATH_ROUND,
    POSTPROCESS_MATH_LESS_THAN,
    POSTPROCESS_MATH_GREATER_THAN,
    POSTPROCESS_MATH_MODULO,
    POSTPROCESS_MATH_ABSOLUTE,
//{{ robobeg: 2018-07-16
    POSTPROCESS_MATH_FLOOR,
    POSTPROCESS_MATH_CEIL,
    POSTPROCESS_MATH_ARCTAN2,
    POSTPROCESS_MATH_FRACT,
    POSTPROCESS_MATH_SQRT,
//}} robobeg: 2018-07-16
} PostprocessMath;

typedef enum PostprocessScaleSpace
{
    POSTPROCESS_SCALE_SPACE_RELATIVE,
    POSTPROCESS_SCALE_SPACE_ABSOLUTE,
    POSTPROCESS_SCALE_SPACE_SCENEPERCENT,
    POSTPROCESS_SCALE_SPACE_RENDERPERCENT,
} PostprocessScaleSpace;

typedef enum PostprocessScaleFrameMethod
{
    POSTPROCESS_SCALE_FRAME_METHOD_STRETCH,
    POSTPROCESS_SCALE_FRAME_METHOD_FIT,
    POSTPROCESS_SCALE_FRAME_METHOD_CROP,
} PostprocessScaleFrameMethod;

#define PASS_VECTOR_MAX	10000.0f

/* custom2 */
//#define CMP_SCALE_RENDERSIZE_FRAME_ASPECT  (1 << 0)
//#define CMP_SCALE_RENDERSIZE_FRAME_CROP    (1 << 1)

/**
 * @brief Possible quality settings
 * @see CompositorContext.quality
 * @ingroup Execution
 */
typedef enum CompositorQuality {
	/** @brief High quality setting */
	COM_QUALITY_HIGH   = 0,
	/** @brief Medium quality setting */
	COM_QUALITY_MEDIUM = 1,
	/** @brief Low quality setting */
	COM_QUALITY_LOW    = 2
} CompositorQuality;


/**
 * @brief Possible priority settings
 * @ingroup Execution
 */
typedef enum CompositorPriority {
	/** @brief High quality setting */
	COM_PRIORITY_HIGH   = 2,
	/** @brief Medium quality setting */
	COM_PRIORITY_MEDIUM = 1,
	/** @brief Low quality setting */
	COM_PRIORITY_LOW    = 0
} CompositorPriority;

// configurable items

// chunk size determination
#define COM_PREVIEW_SIZE 140.0f
//#define COM_OPENCL_ENABLED
//#define COM_DEBUG

// workscheduler threading models
/**
 * COM_TM_QUEUE is a multithreaded model, which uses the BLI_thread_queue pattern. This is the default option.
 */
#define COM_TM_QUEUE 1

/**
 * COM_TM_NOTHREAD is a single threading model, everything is executed in the caller thread. easy for debugging
 */
#define COM_TM_NOTHREAD 0

/**
 * COM_CURRENT_THREADING_MODEL can be one of the above, COM_TM_QUEUE is currently default.
 */
#define COM_CURRENT_THREADING_MODEL COM_TM_QUEUE
// chunk order
/**
 * @brief The order of chunks to be scheduled
 * @ingroup Execution
 */
typedef enum OrderOfChunks {
	/** @brief order from a distance to centerX/centerY */
	COM_TO_CENTER_OUT = 0,
	/** @brief order randomly */
	COM_TO_RANDOM = 1,
	/** @brief no ordering */
	COM_TO_TOP_DOWN = 2,
	/** @brief experimental ordering with 9 hotspots */
	COM_TO_RULE_OF_THIRDS = 3
} OrderOfChunks;

#define COM_ORDER_OF_CHUNKS_DEFAULT COM_TO_CENTER_OUT

#define COM_RULE_OF_THIRDS_DIVIDER 100.0f

#define COM_NUM_CHANNELS_VALUE 1
#define COM_NUM_CHANNELS_VECTOR 3
#define COM_NUM_CHANNELS_COLOR 4

#define COM_BLUR_BOKEH_PIXELS 512





CCL_NAMESPACE_END
#endif  /* __POSTPROCESS_DEFINES_H__ */
