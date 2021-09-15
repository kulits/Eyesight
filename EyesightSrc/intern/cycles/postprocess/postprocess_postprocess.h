



#ifndef _POSTPROCESS_Postprocess_h
#define _POSTPROCESS_Postprocess_h

#include "util/util_bli_color_types.h"
//#include "DNA_node_types.h"
#include "postprocess/postprocess_node.h"
//#include "BKE_text.h"
#include "postprocess/postprocess_executiongroup.h"
#include "postprocess/postprocess_nodeoperation.h"
#include "postprocess/postprocess_image.h"

#include "graph/node.h"
//#include "util/util_xml.h"
#include "util/util_task.h"
#include "util/util_vector.h"



CCL_NAMESPACE_BEGIN

class ExecutionGroup;
/**
 * @page execution Execution model
 * In order to get to an efficient model for execution, several steps are being done. these steps are explained below.
 *
 * @section EM_Step1 Step 1: translating blender node system to the new compsitor system
 * Blenders node structure is based on C structs (DNA). These structs are not efficient in the new architecture.
 * We want to use classes in order to simplify the system.
 * during this step the blender node_tree is evaluated and converted to a CPP node system.
 *
 * @see Postprocess
 * @see Converter.convert
 * @see Node
 *
 * @section EM_Step2 Step2: translating nodes to operations
 * Ungrouping the GroupNodes. Group nodes are node_tree's in node_tree's.
 * The new system only supports a single level of node_tree. We will 'flatten' the system in a single level.
 * @see GroupNode
 * @see PostprocessHelper.ungroup
 *
 * Every node has the ability to convert itself to operations. The node itself is responsible to create a correct
 * NodeOperation setup based on its internal settings.
 * Most Node only need to convert it to its NodeOperation. Like a ColorToBWNode doesn't check anything,
 * but replaces itself with a ConvertColorToBWOperation.
 * More complex nodes can use different NodeOperation based on settings; like MixNode.
 * based on the selected Mixtype a different operation will be used.
 * for more information see the page about creating new Nodes. [@subpage newnode]
 *
 * @see Postprocess.convertToOperations
 * @see Node.convertToOperations
 * @see NodeOperation base class for all operations in the system
 *
 * @section EM_Step3 Step3: add additional conversions to the operation system
 *   - Data type conversions: the system has 3 data types COM_DT_VALUE, COM_DT_VECTOR, COM_DT_COLOR.
 *     The user can connect a Value socket to a color socket.
 *     As values are ordered differently than colors a conversion happens.
 *
 *   - Image size conversions: the system can automatically convert when resolutions do not match.
 *     An PostprocessInput has a resize mode. This can be any of the following settings.
 *     - [@ref InputSocketResizeMode.COM_SC_CENTER]: The center of both images are aligned
 *     - [@ref InputSocketResizeMode.COM_SC_FIT_WIDTH]: The width of both images are aligned
 *     - [@ref InputSocketResizeMode.COM_SC_FIT_HEIGHT]: the height of both images are aligned
 *     - [@ref InputSocketResizeMode.COM_SC_FIT]: The width, or the height of both images are aligned to make sure that it fits.
 *     - [@ref InputSocketResizeMode.COM_SC_STRETCH]: The width and the height of both images are aligned
 *     - [@ref InputSocketResizeMode.COM_SC_NO_RESIZE]: bottom left of the images are aligned.
 *
 * @see Converter.convertSocketDataCategory Datatype conversions
 * @see Converter.convertResolution Image size conversions
 *
 * @section EM_Step4 Step4: group operations in executions groups
 * ExecutionGroup are groups of operations that are calculated as being one bigger operation.
 * All operations will be part of an ExecutionGroup.
 * Complex nodes will be added to separate groups. Between ExecutionGroup's the data will be stored in MemoryBuffers.
 * ReadBufferOperations and WriteBufferOperations are added where needed.
 *
 * <pre>
 *
 *        +------------------------------+      +----------------+
 *        | ExecutionGroup A             |      |ExecutionGroup B|   ExecutionGroup
 *        | +----------+     +----------+|      |+----------+    |
 *   /----->| Operation|---->| Operation|-\ /--->| Operation|-\  |   NodeOperation
 *   |    | | A        |     | B        ||| |   || C        | |  |
 *   |    | | cFFA     |  /->| cFFA     ||| |   || cFFA     | |  |
 *   |    | +----------+  |  +----------+|| |   |+----------+ |  |
 *   |    +---------------|--------------+v |   +-------------v--+
 * +-*----+           +---*--+         +--*-*--+           +--*----+
 * |inputA|           |inputB|         |outputA|           |outputB| MemoryBuffer
 * |cFAA  |           |cFAA  |         |cFAA   |           |cFAA   |
 * +------+           +------+         +-------+           +-------+
 * </pre>
 * @see Postprocess.groupOperations method doing this step
 * @see Postprocess.addReadWriteBufferOperations
 * @see NodeOperation.isComplex
 * @see ExecutionGroup class representing the ExecutionGroup
 */

/**
 * @brief the Postprocess contains the whole compositor tree.
 */

class Scene;
class PostprocessGraph;




class Postprocess : public Node
{
public:

    NODE_DECLARE

	typedef std::vector<NodeOperation*> Operations;
	typedef std::vector<ExecutionGroup*> Groups;

    CompositorQuality   quality;
    int                 chunk_size;
    bool                use_opencl;
    bool                use_groupnode_buffer;

    ColorManagedViewSettings
                        view_settings;

    ColorManagedDisplaySettings display_settings;

    enum EState
    {
        STATE_INITIALIZED = 1,
        STATE_PREPARED = 2,
        STATE_EXECUTED = 3,
    };

    EState              GetState() const { return m_eState; }

private:

    EState              m_eState;

	/**
	 * @brief the context used during execution
	 */
	CompositorContext   m_context;

	/**
	 * @brief vector of operations
	 */
	Operations          m_operations;

	/**
	 * @brief vector of groups
	 */
	Groups              m_groups;

    TaskPool            m_task_pool;

    vector<PostprocessImageBase*>
                        m_vecImages;


private: //methods
	/**
	 * find all execution group with output nodes
	 */
//{{ robobeg : 2017-10-31
	//void findOutputExecutionGroup(vector<ExecutionGroup *> *result, CompositorPriority priority) const;
//}} robobeg : 2017-10-31
	
	/**
	 * find all execution group with output nodes
	 */
	void findOutputExecutionGroup(vector<ExecutionGroup *> *result) const;

public:
	/**
	 * @brief Create a new Postprocess and initialize it with the
	 * editingtree.
	 *
	 * @param editingtree [bNodeTree *]
	 * @param rendering [true false]
	 */
//{{ robobeg : 2017-10-26
	//Postprocess(RenderData *rd, Scene *scene, bNodeTree *editingtree, bool rendering, bool fastcalculation,
	//                const ColorManagedViewSettings *viewSettings, const ColorManagedDisplaySettings *displaySettings,
	//                const char *viewName);
    Postprocess();

    //Postprocess(Scene *scene, pugi::xml_node editingtree, bool rendering, bool fastcalculation,
    //    const ColorManagedViewSettings *viewSettings, const ColorManagedDisplaySettings *displaySettings,
    //    const char *viewName);
//}} robobeg : 2017-10-26

	/**
	 * Destructor
	 */
	~Postprocess();

//{{ robobeg : 2017-10-31

    EState      get_state() const { return m_eState; }

    void        prepare( const std::string& strBasePath, int resx, int resy, int bufx, int bufy, float focaldistance, PostprocessGraph* graph);
//}} robobeg : 2017-10-31


	void set_operations(const Operations &operations, const Groups &groups);

	/**
	 * @brief execute this system
	 *  - initialize the NodeOperation's and ExecutionGroup's
	 *  - schedule the output ExecutionGroup's based on their priority
	 *  - deinitialize the ExecutionGroup's and NodeOperation's
	 */
	void        execute();
    void        reset_to_prepare();

	/**
	 * @brief get the reference to the compositor context
	 */
	const CompositorContext &getContext() const { return this->m_context; }


    void        schedule(ExecutionGroup* group, unsigned int chunkNumber);

    void        wait_until_finish();

    const PostprocessImageBase* add_image(const string& filename);

private:

//{{ robobeg : 2017-10-31
	//void executeGroups(CompositorPriority priority);
    void executeGroups();
//}} robobeg : 2017-10-31

	/* allow the DebugInfo class to look at internals */
	friend class DebugInfo;

//#ifdef WITH_CXX_GUARDEDALLOC
//	MEM_CXX_CLASS_ALLOC_FUNCS("COM:Postprocess")
//#endif

    void        delete_images();
    
};

CCL_NAMESPACE_END
#endif /* _COM_Postprocess_h */
