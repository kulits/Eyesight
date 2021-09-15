/*
 * Copyright 2011-2013 Blender Foundation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef __TILE_H__
#define __TILE_H__

#include <limits.h>

#include "render/buffers.h"
#include "util/util_list.h"

CCL_NAMESPACE_BEGIN

/* Tile */

class Tile {
public:
	int index;
	int x, y, w, h;
	int device;
	/* RENDER: The tile has to be rendered.
	 * RENDERED: The tile has been rendered, but can't be denoised yet (waiting for neighbors).
	 * DENOISE: The tile can be denoised now.
	 * DENOISED: The tile has been denoised, but can't be freed yet (waiting for neighbors).
	 * DONE: The tile is finished and has been freed. */
//{{ robobeg: 2018-05-24
	//typedef enum { RENDER = 0, RENDERED, DENOISE, DENOISED, DONE } State;
    typedef enum { RENDER = 0, RENDERED, DENOISE, DONE } State;
//}} robobeg: 2018-05-24
	State state;
	RenderBuffers           *buffers;
//{{ Robobeg: 2018-05-28
    vector<RenderBuffers*>   vecpDenoiseBuffers;
    int                     render_index;
    int                     denoise_device;
    int                     denoise_index;
//}} Robobeg: 2018-05-28

	Tile()
	{}

	Tile(int index_, int x_, int y_, int w_, int h_, int device_, State state_ = RENDER)
	: index(index_), x(x_), y(y_), w(w_), h(h_), 
    device(device_), state(state_), buffers(NULL),
//{{ Robobeg: 2018-05-28
    vecpDenoiseBuffers(),
    render_index(-1),
    denoise_device(-1),
    denoise_index(-1)
//}} Robobeg: 2018-05-28
    {}
};

/* Tile order */

/* Note: this should match enum_tile_order in properties.py */
enum TileOrder {
	TILE_CENTER = 0,
	TILE_RIGHT_TO_LEFT = 1,
	TILE_LEFT_TO_RIGHT = 2,
	TILE_TOP_TO_BOTTOM = 3,
	TILE_BOTTOM_TO_TOP = 4,
	TILE_HILBERT_SPIRAL = 5,
};

/* Tile Manager */

class TileManager {
public:
//{{ robobeg: 2018-05-28
	//BufferParams params;
    BufferParams m_bufferParams__sessionthread;
//}} robobeg: 2018-05-28

	struct State {
		vector<Tile> tiles;
		int tile_stride;
		BufferParams buffer;
		int sample;
		int num_samples;
		int resolution_divider;
		int num_tiles;
//{{ robobeg: 2018-05-28
        int frame;
        //int num_frames;
//}} robobeg: 2018-05-28

		/* Total samples over all pixels: Generally num_samples*num_pixels,
		 * but can be higher due to the initial resolution division for previews. */
		uint64_t total_pixel_samples;
//{{ robobeg: 2018-06-25
        uint64_t total_denoise_samples;
//}} robobeg: 2018-06-25

		/* These lists contain the indices of the tiles to be rendered/denoised and are used
		 * when acquiring a new tile for the device.
		 * Each list in each vector is for one logical device. */
//{{ robobeg: 2018-05-28
		//vector<list<int> > render_tiles;
		//vector<list<int> > denoising_tiles;
        vector<vector<int> > render_tiles;
        vector<vector<int> > denoising_tiles;
//}} robobeg: 2018-05-28
	} state;

    thread_mutex state_cache_mutex;
    struct StateCache {
        vector<Tile*> tiles;
        int tile_stride;
        BufferParams buffer;
    } state_cache;

	int num_samples;

	TileManager(bool progressive, int num_samples, int2 tile_size, int start_resolution,
	            bool preserve_tile_device, bool background, TileOrder tile_order, 
//{{ robobeg: 2018-03-30                
                //bool keep_tile_buffers,
//}} robobeg: 2018-03-30                
                int num_devices = 1, int pixel_size = 1
                
                
                );
	~TileManager();

	void device_free();
    void reset__sessionthread(const BufferParams& params, int num_samples);
//{{ robobeg: 2018-05-28
    void reset_for_next_frame__sessionthread(int num_samples);
//}} robobeg: 2018-05-28

    bool next__sessionthread();
//{{ robobeg : 2017-10-18
	//unsigned get_num_tiles(int device = 0);
//}} robobeg : 2017-10-18
//{{ robobeg: 2018-05-24
    //bool next_tile__tile_mutex__devicetask(Tile* &tile, int device = 0);
    bool next_tile__tile_mutex(Tile* &tile, Device* pDevice, int device, RenderTile::Task);
	bool is_tiles_done__tile_mutex(RenderTile::Task);
//}} robobeg: 2018-05-24
//{{ robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING 
	//bool finish_tile(int index, bool& delete_tile);
    bool finish_tile__tile_mutex(const RenderTile& rtile);
//}} robobeg: 2018-03-14, LIGHT_ROUND_ROBIN_SAMPLING 

    enum EAppendResult
    {
        APPEND_NONE = 0,
        APPEND_INCOMPLETE = 1,
        APPEND_COMPLETE = 2,
    };
    EAppendResult   append_to_denoise_buffers__tile_mutex();


//{{ robobeg : 2017-10-17
	//void set_tile_order(TileOrder tile_order_) { tile_order = tile_order_; }
//}} robobeg : 2017-10-17

	/* ** Sample range rendering. ** */

//{{ robobeg : 2017-10-17
	///* Start sample in the range. */
	//int range_start_sample;

	///* Number to samples in the rendering range. */
	//int range_num_samples;
//}} robobeg : 2017-10-17

	/* Get number of actual samples to render. */
	int get_num_effective_samples();

	/* Schedule tiles for denoising after they've been rendered. */
	bool schedule_denoising;
//{{ robobeg: 20180-05-28
    int  denoising_temporal_radius;
    int  denoising_final_temporal_radius;
//}} robobeg: 20180-05-28
    bool preserve_tile_device;

    //bool is_keep_tile_buffers() const { return keep_tile_buffers;  }

protected:

    void _set_samples__sessionthread(int num_samples);

    bool _done__sessionthread();

    void _set_tiles__sessionthread();

	bool progressive;
	int2 tile_size;
	TileOrder tile_order;
	int start_resolution;
	int pixel_size;
	int num_devices;
//{{ robobeg: 2018-03-30 
    //bool keep_tile_buffers;
//}} robobeg: 2018-03-30 

	/* in some cases it is important that the same tile will be returned for the same
	 * device it was originally generated for (i.e. viewport rendering when buffer is
	 * allocating once for tile and then always used by it)
	 *
	 * in other cases any tile could be handled by any device (i.e. final rendering
	 * without progressive refine)
	 */
	//bool preserve_tile_device;

	/* for background render tiles should exactly match render parts generated from
	 * blender side, which means image first gets split into tiles and then tiles are
	 * assigning to render devices
	 *
	 * however viewport rendering expects tiles to be allocated in a special way,
	 * meaning image is being sliced horizontally first and every device handles
	 * it's own slice
	 */
	bool background;

	/* Generate tile list, return number of tiles. */
//{{ robobeg: 2018-05-24
    //int _gen_tiles__sessionthread(bool sliced);
    int _gen_tiles__sessionthread();
//}} robobeg: 2018-05-24
    void _gen_render_tiles__sessionthread();

//{{ robobeg: 2018-05-28
	//int get_neighbor_index(int index, int neighbor);
	//bool check_neighbor_state(int index, Tile::State state);
//}} robobeg: 2018-05-28
};

CCL_NAMESPACE_END

#endif /* __TILE_H__ */

