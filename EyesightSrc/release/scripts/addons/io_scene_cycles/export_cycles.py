import sys
import random
import math
import os
import mathutils
import bpy.types
import xml.etree.ElementTree as etree
import xml.dom.minidom as dom
import _cycles


#_options = {}
#def export_cycles(fp, scene, inline_textures=False):
def export_cycles(fp, scene, params):
    #global _options
    #_options = {
    #    'inline_textures': True
    #}

    fp.write("<?xml version='1.0' encoding='utf-8' ?>\n")
          
    if params['include_main']:
        fp.write("<eyesight version='{}.{}'>\n\n".format(_cycles.eyesight_version[0], _cycles.eyesight_version[1]) )
    else:
        fp.write("<eyesight>\n\n")

    if params['include_main']:
        write( write_integrator(scene), fp, 1 )
        write( write_film(scene), fp, 1 )
		
    group_set = set()            
        
    if params['include_background']:
        write_background(scene, group_set, fp, 1 )
	
    if params['include_main']:
        #write( write_curves(scene), fp, 1)
        write_include_image_format(fp, 1)
        write_include_movie_format(fp, 1)

        
    if params['include_material']:
        material_set = set()
        collect_scene_object_materials( scene, scene.objects, material_set, group_set, fp, 1,  )

    if params['include_main']:
        write_include_camera_light(fp, 1)
		
    if params['include_cameralight']:
        #for node in gen_scene_nodes(scene, scene.objects, material_set):
        for node in gen_scene_nodes(scene, scene.objects):
            if node is not None:
                write(node, fp, 1)       
        
    if params['include_postprocess']:
        write_postprocess(scene, fp, 1)
            
    fp.write("</eyesight>\n")

    return {'FINISHED'}

    
def RAMP_TABLE_SIZE():
    return 256


def collect_group(node_tree, group_set, skip_top, compositor, fp, level):
    
    if node_tree is None:
        return
    if ( compositor == False and node_tree.type != 'SHADER' ) or ( compositor == True and node_tree.type != 'COMPOSITION' ):
        return

    nodes, links = node_tree.nodes, node_tree.links

    input_counter = 0
    for node in nodes:       
        if node.type == 'GROUP' and node.node_tree is not None:
            if node.node_tree.name in group_set:
                continue
            group_set.add( node.node_tree.name )
            collect_group( node.node_tree, group_set, False, compositor, fp, level )

    if not skip_top:
        attr = { 'name': node_tree.name }
        if compositor:
            xmlnode = etree.Element('pp_group', attr )
        else:
            xmlnode = etree.Element('group', attr)
        xmlsubnode = write_node_tree(node_tree, {}, False, compositor, False)
        xmlnode.append(xmlsubnode)
        write(xmlnode, fp, level)
        xmlnode = None
        xmlsubnode = None


          
def collect_scene_object_materials( scene, objects, material_set, group_set, fp, level):   

    for object in objects:
        if object.parent is None:
            collect_object_materials( scene, object, material_set, group_set, fp, level)

          
            
def collect_object_materials( scene, object, material_set, group_set, fp, level):   

    if object.type == 'MESH':
        if object.hide_render == False:
            for material_slot in object.material_slots:
                if material_slot is None or material_slot.material is None:
                    raise Exception("object %s has invalid materials" % object.name)
                material = material_slot.material
                if material.name in material_set:
                    continue
                material_set.add( material.name )
                attr = {}
                attr['name'] = str(material.name)
                attr['use_mis'] = str(material.cycles.sample_as_light)
                attr['use_transparent_shadow'] = str(material.cycles.use_transparent_shadow)
                attr['heterogeneous_volume'] = str(not material.cycles.homogeneous_volume)
                attr['volume_sampling_method'] = str(material.cycles.volume_sampling).lower()
                attr['volume_interpolation_method'] = str(material.cycles.volume_interpolation).lower()              
# {{ azureheaven : 2019-01-21, Subdivision
                #attr['displacement_method'] = 'bump'
                attr['displacement_method'] = str(material.cycles.displacement_method).lower()
# }} azureheaven : 2019-01-21, Subdivision
                attr['use_local_tuning'] = str(material.cycles.use_local_tuning)
                if material.cycles.use_local_tuning:
                    attr['diffuse_ao_factor'] = str(material.cycles.diffuse_ao_factor)
                    attr['glossy_ao_factor'] = str(material.cycles.glossy_ao_factor)
                    attr['transmission_ao_factor'] = str(material.cycles.transmission_ao_factor)
                    attr['subsurface_ao_factor'] = str(material.cycles.subsurface_ao_factor)
                    attr['subsurface_factor'] = str(material.cycles.subsurface_factor)
#{{ robobeg: 2019-09-23, DENOISE ENHANCE REFLECTION
                attr['denoise_enhance_reflection'] = str(material.cycles.denoise_enhance_reflection)
                attr['denoise_enhance_transmission'] = str(material.cycles.denoise_enhance_transmission)
#}} robobeg: 2019-09-23, DENOISE ENHANCE REFLECTION
                use_shader = material_slot.material.use_nodes == True and material_slot.material is not None
                if use_shader == False:
                    attr['diffuse_color'] = space_separated_float3(material.diffuse_color)                    
                material_node = etree.Element('material', attr)
                if use_shader == True and material.node_tree:
                    collect_group( material.node_tree, group_set, True, False, fp, level )
                    shader_node = write_node_tree(material.node_tree, {}, True, False, False)
                    if shader_node is not None:
                        material_node.append(shader_node)
                write( material_node, fp, level )               

    if object.children is not None:
        for child in object.children:
            if child is not None:
                collect_object_materials( scene, child, material_set, group_set, fp, level)
    
    
def write_background(scene, group_set, fp, level):

    cscene = scene.cycles;
    world = scene.world;
    
    attr = {}

    attr['transparent'] = str(scene.cycles.film_transparent)
    
    if world.light_settings.use_ambient_occlusion:
        attr['ao_factor'] = str(world.light_settings.ao_factor)
    else:
        attr['ao_factor'] = '0.0'
    attr['ao_distance'] = str(world.light_settings.distance)

    attr['transparent'] = str(cscene.film_transparent)
    attr['transparent_glass'] = str(cscene.film_transparent_glass)
    attr['transparent_roughness_threshold'] = str(cscene.film_transparent_roughness)
    
    #attr['sample_as_light'] = str(world.cycles.sample_as_light)
    attr['sample_map_resolution'] = str(world.cycles.sample_map_resolution)
    attr['max_bounces'] = str(world.cycles.max_bounces)
    samples = world.cycles.samples
    attr['samples'] = str((samples * samples) if scene.cycles.use_square_samples else samples)        

    use_shader = world.use_nodes == True and world.node_tree is not None
    if not use_shader:
        attr['horizon_color'] = space_separated_float3(world.horizon_color)
    attr['heterogeneous_volume'] = str(not world.cycles.homogeneous_volume)
    attr['volume_sampling_method'] = str(world.cycles.volume_sampling).lower()
    attr['volume_interpolation_method'] = str(world.cycles.volume_interpolation).lower()

    attr.update( gen_world_visiblity_attr(world) )

    node = etree.Element('background', attr)

    if use_shader:
        collect_group( world.node_tree, group_set, True, False, fp, level )
        shader_node = write_node_tree(world.node_tree, {}, True, False, False )  
        if shader_node is not None:
            node.append(shader_node)

    write( node, fp, level )
    
def write_include_image_format(fp, level):
    attr = {}
    attr['src'] = "settings_image_format.xml"
    node = etree.Element('include', attr )
    write( node, fp, level)
    
def write_include_movie_format(fp, level):
    attr = {}
    attr['src'] = "settings_movie_format.xml"
    node = etree.Element('include', attr )
    write( node, fp, level)
	
def write_include_camera_light(fp, level):
    attr = {}
    attr['src'] = "settings_camera_light.xml"
    node = etree.Element('include', attr )
    write( node, fp, level)	

    
    
#def gen_scene_nodes(scene, objects, material_set):
def gen_scene_nodes(scene, objects):

    for object in objects:
        if object.parent is None:
            #yield  write_object(scene, object, material_set)
            yield  write_object(scene, object)

        
#def write_object(scene, object, material_set):
def write_object(scene, object):

    node = None
    effective = False

    #if object.type == 'MESH':
    #    if object.hide_render is False:
    #        matrix = object.matrix_local
    #        node = etree.Element('transform', { 'matrix': space_separated_matrix(matrix) })
    #        mesh_node = write_mesh(object, material_set)
    #        if mesh_node is not None:
    #            node.append(mesh_node)
    #            effective = True
    #elif object.type == 'LAMP':
    if object.type == 'LAMP':
        if object.hide_render is False:   
            matrix = object.matrix_local
            node = etree.Element('transform', { 'matrix': space_separated_matrix(matrix) })
            light_node = write_light(scene, object)
            if light_node is not None:
                node.append(light_node)
                effective = True
    elif object.type == 'CAMERA':
        matrix = object.matrix_local
        #rot = mathutils.Matrix.Rotation(math.pi, 4, 'X')
        #matrix = matrix.copy() * rot
        node = etree.Element('transform', { 'matrix': space_separated_matrix(matrix) })
        camera_node = write_camera(scene, object)
        if camera_node is not None:
            node.append(camera_node)
            effective = True

    if object.children is not None:           
        matrix = object.matrix_local
        if node is None:
            node = etree.Element('transform', { 'matrix': space_separated_matrix(matrix) })
        for child in object.children:
            if child is not None:
                #cnode = write_object(scene, child, material_set)
                cnode = write_object(scene, child)
                if cnode is not None:
                    node.append(cnode)
                    effective = True
    
    if effective == False:
        #raise NotImplementedError('Object type: %r' % object.type)
        print('not exported Object type: %r' % object.type)
        node = None

    return node        
        

def write_camera(scene, object):

    #scale = scene.render.resolution_percentage / 100.0
    #size_x = int(scene.render.resolution_x * scale)
    #size_y = int(scene.render.resolution_y * scale)

    render = scene.render
    cscene = scene.cycles
    camera = object.data
    ccamera = camera.cycles
    



    if camera.type == 'ORTHO':
        camera_type = 'orthogonal'
    elif camera.type == 'PERSP':
        camera_type = 'perspective'
    elif camera.type == 'PANO':
        camera_type = 'panorama'
    else:
        raise Exception('Camera type %r unknown!' % camera.type)
        
    #blender_camera_from_object
    attr = {
        'type': camera_type,
        'name': object.name,
        'farclip': str(camera.clip_end),
        'nearclip': str(camera.clip_start),
        'interocular_distance': str(camera.stereo.interocular_distance),
        'convergence_distance': str(float(inf) if camera.stereo.convergence_mode == 'PARALLEL' else camera.stereo.convergence_distance),
        #'use_spherical_stereo':  ref b_engine.use_spherical_stereo


        
        #blender params
        'eyesight.ortho_scale': str(camera.ortho_scale),
        'eyesight.lens_mm': str(camera.lens),
 
        #aperture_size: str(ccamera.aperture_size),
        'eyesight.shift.x': str(camera.shift_x),
        'eyesight.shift.y': str(camera.shift_y),
        #'eyesight.offset.x': str(camera.offset_x),
        #'eyesight.offset.y': str(camera.offset_y),
        'sensor_fit': 'horizontal' if camera.sensor_fit != 'vertical' else 'vertical',
        'sensor_size_mm' : str(camera.sensor_width if  camera.sensor_fit != 'vertical' else camera.sensor_height) 
    }        

    focal_distance = 0.0
    if camera.dof_object is None:
        focal_distance = camera.dof_distance
    else:
        obmat = object.matrix_world.copy()
        obmat.normalize()
        dofmat = camera.dof_object.matrix_world
        view_dir = obmat.col[2].to_3d()
        dof_dir = obmat.translation - dofmat.translation
        focal_distance = math.fabs(view_dir.dot(dof_dir))
    attr['focaldistance'] = str(focal_distance)

    attr['eyesight.aperture_type'] = str(ccamera.aperture_type).lower()
    if ccamera.aperture_type == 'FSTOP':
        attr['eyesight.aperture_fstop'] = str(ccamera.aperture_fstop)
    else:
        attr['aperturesize'] = str(ccamera.aperture_size)

    attr['blades'] = str(ccamera.aperture_blades)
    attr['bladesrotation_deg'] = str(ccamera.aperture_rotation * 180.0 / math.pi)
    attr['aperture_ratio'] = str(ccamera.aperture_ratio)
       
#{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    ocycles = object.cycles
    attr['material_scale'] = str(ocycles.material_scale)
#}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

    if camera_type == 'panorama':
        attr.update( {
            'panorama_type': str(ccamera.panorama_type).lower(),
            'fisheye_fov_deg': str(ccamera.fisheye_fov * 180.0 / math.pi ),
            'fisheye_lens_mm': str(ccamera.fisheye_lens),
            'latitude_min_deg': str(ccamera.latitude_min * 180.0 / math.pi),
            'latitude_max_deg': str(ccamera.latitude_max * 180.0 / math.pi),
            'longitude_min_deg': str(ccamera.longitude_min * 180.0 / math.pi),
            'longitude_max_deg': str(ccamera.longitude_max * 180.0 / math.pi),
            } )

    if  render.use_border:
        attr.update( {
            'border.left': str(render.border_min_x),
            'border.right': str(render.border_max_x),
            'border.bottom': str(render.border_min_y),
            'border.top': str(render.border_max_y),
        })

    if camera.stereo.use_pole_merge:
        attr.update( {
        'use_pole_merge': str(camera.stereo.use_pole_merge),
        'pole_merge_angle_from_deg': str(camera.stereo.pole_merge_angle_from * 180.0 / math.pi),
        'pole_merge_angle_to_deg': str(camera.stereo.pole_merge_angle_to * 180.0 / math.pi),
        })

    #sync_camera

    attr['shutter_curve'] = space_separated_curvemapping_to_array( render.motion_blur_shutter_curve, RAMP_TABLE_SIZE(), 1)

    attr.update({
        'shuttertime': str(render.motion_blur_shutter),
        'motion_position': str(cscene.motion_blur_position).lower(),
        'rolling_shutter_type': str(cscene.rolling_shutter_type).lower(),
        'rolling_shutter_duration': str(cscene.rolling_shutter_duration),
        'offscreen_dicing_scale': str(cscene.offscreen_dicing_scale),
        #shutter_curve: curvemapping_to_array(b_shutter_curve, bcam.shutter_curve, RAMP_TABLE_SIZE);

        #matrix // how?
        # fov = 2.0f * atanf((0.5f * sensor_size) / bcam->lens / aspectratio);

        # blender params
        'eyesight.pixelaspect.x': str(render.pixel_aspect_x),
        'eyesight.pixelaspect.y': str(render.pixel_aspect_y),
        'resolution_x': str(render.resolution_x),
        'resolution_y': str(render.resolution_y),
        'resolution_percentage': str(render.resolution_percentage),
        
        #use_spherical_stereo
        #stereo_eye
        #fov
        #sensorwidth
        #sensorheight
        #viewplane.left
        #viewplane.right
        #viewplane.bottom
        #viewplane.top
    })

    return etree.Element('camera', attr )


    
def write_integrator(scene):
    
    cscene = scene.cycles
    square = scene.cycles.use_square_samples
    render = scene.render

    attr = {
        #'min_bounce': str(cscene.min_bounces),
        'max_bounce': str(cscene.max_bounces),
        'normal_bounce': str(cscene.normal_bounces),
        'extra_bounce_overhead': str(cscene.extra_bounce_overheads),
        
        'max_diffuse_bounce': str(cscene.diffuse_bounces),
        'max_glossy_bounce': str(cscene.glossy_bounces),
        'max_glassy_bounce': str(cscene.glassy_bounces),
        'max_transmission_bounce': str(cscene.transmission_bounces),
        'max_volume_bounce': str(cscene.volume_bounces),
        
        #'transparent_min_bounce': str(cscene.transparent_min_bounces),
        'transparent_max_bounce': str(cscene.transparent_max_bounces),
        #'transparent_shadow': str(cscene.use_transparent_shadows),
    
        'volume_max_steps': str(cscene.volume_max_steps),
        'volume_step_size': str(cscene.volume_step_size),   
    
        'ao_bounces': str(cscene.ao_bounces_render if scene.render.use_simplify else 0),

        'caustics_reflective': str(cscene.caustics_reflective),
        'caustics_refractive': str(cscene.caustics_refractive),
        'filter_glossy': str(cscene.blur_glossy),
#{{ robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
        'eyesight.mesh_light_sampling_weight': str(cscene.mesh_light_sampling_weight),
#}} robobeg: 2018-03-14, MESH_LIGHT_SAMPLING_WEIGHT
        'seed': str(cscene.seed),
        'eyesight.use_animated_seed': str(cscene.use_animated_seed),
        'sample_clamp_direct': str(cscene.sample_clamp_direct),
        'sample_clamp_indirect': str(cscene.sample_clamp_indirect),
        'motion_blur': str(scene.render.use_motion_blur),
        
        'aa_samples': str( ( cscene.aa_samples * cscene.aa_samples ) if square else cscene.aa_samples ),
        'diffuse_samples': str( ( cscene.diffuse_samples * cscene.diffuse_samples ) if square else cscene.diffuse_samples ),
        'glossy_samples': str( (cscene.glossy_samples * cscene.glossy_samples ) if square else  cscene.glossy_samples ),
        'transmission_samples': str( ( cscene.transmission_samples * cscene.transmission_samples ) if square else cscene.transmission_samples ),
        'ao_samples': str( ( cscene.ao_samples * cscene.ao_samples ) if square else cscene.ao_samples ),
        'mesh_light_samples': str( ( cscene.mesh_light_samples * cscene.mesh_light_samples ) if square else cscene.mesh_light_samples ),
        'subsurface_samples': str( ( cscene.subsurface_samples * cscene.subsurface_samples ) if square else cscene.subsurface_samples ),
        'volume_samples': str( ( cscene.volume_samples * cscene.volume_samples ) if square else cscene.volume_samples ),
        #start_sample: str(cscene.),
        
        'sample_all_light_direct': str(cscene.sample_all_lights_direct),
        'sample_all_light_indirect': str(cscene.sample_all_lights_indirect),
        'light_sampling_threshold': str(cscene.light_sampling_threshold),
#{{ robobeg: 2018-03-14, CAMERA_RAY_DENOISE
        #'camera_ray_denoise': str(cscene.camera_ray_denoise),
#}} robobeg: 2018-03-14, CAMERA_RAY_DENOISE
#{{ robobeg: 2018-04-08
        'mis_cutoff': str(cscene.mis_cutoff),
#}} robobeg: 2018-04-08
#{{ robobeg: 2018-04-19, REFLECT AO FACTOR
        'diffuse_ao_factor': str(cscene.diffuse_ao_factor),
        'glossy_ao_factor': str(cscene.glossy_ao_factor),
        'transmission_ao_factor': str(cscene.transmission_ao_factor),
        'subsurface_ao_factor': str(cscene.subsurface_ao_factor),
#}} robobeg: 2018-04-19, REFLECT AO FACTOR
#{{ robobeg: 2018-04-14, MULTIPLE SUBSCATTERING        
        'subsurface_hits': str(cscene.subsurface_hits),
        'subsurface_cutoff': str(cscene.subsurface_cutoff),
        'subsurface_factor': str(cscene.subsurface_factor),
        #'subsurface_transmit': str(cscene.subsurface_transmit),
#}} robobeg: 2018-04-14, MULTIPLE SUBSCATTERING        
        'method': str(cscene.progressive).lower(),

        #'keep_gpu_busy': str(cscene.keep_gpu_busy),
        
        'sampling_pattern': str(cscene.sampling_pattern).lower(),
#{{ robobeg: 2018-04-19
        'color_weighting': str(cscene.color_weighting).lower(),
#}} robobeg: 2018-04-19
#{{ robobeg: 2019-10-02
        'noise_reduce_fraction': str(cscene.noise_reduce_fraction),
#}} robobeg: 2019-10-02
        'eyesight.samples': str( ( cscene.samples * cscene.samples ) if square else cscene.samples ),
        'eyesight.use_progressive_refine': str(cscene.use_progressive_refine),
        'eyesight.tile_order': str(cscene.tile_order).lower(),
        'eyesight.tile_x': str(render.tile_x),
        'eyesight.tile_y': str(render.tile_y),
        'eyesight.use_bvh_spatial_split': str(cscene.debug_use_spatial_splits),
        'eyesight.use_bvh_unaligned_nodes': str(cscene.debug_use_hair_bvh),
        'eyesight.num_bvh_time_steps': str(cscene.debug_bvh_time_steps),

#{{ azureheaven : 2019, Subdivision
        'eyesight.dicing_rate': str(cscene.dicing_rate),
        'eyesight.max_subdivisions': str(cscene.max_subdivisions),
        'eyesight.offscreen_dicing_scale': str(cscene.offscreen_dicing_scale),
#}} azureheaven : 2019, Subdivision
#{{ azureheaven, 2019-01-23, Adaptive Image Resolution
        'eyesight.use_mip': str(cscene.use_mip),
        'eyesight.show_mip_lvl': str(cscene.show_mip_lvl),
        'eyesight.texel_per_pixel': str(cscene.texel_per_pixel),
        'eyesight.max_mip_lvl': str(cscene.max_mip_lvl),
#}} azureheaven, 2019-01-23, Adaptive Image Resolution
		
        #'camera': scene.camera.name if scene.camera is not None else ''
    }

    return etree.Element('integrator', attr )
    
#{{ azureheaven, 2019-01-23, Adaptive Image Resolution
def write_scene_params(scene):
    if scene.use_mip:
        attr = { 
            'use_mip': 'True',
            'show_mip_lvl': str(scene.show_mip_lvl),
            'texel_per_pixel': str(scene.texel_per_pixel),
            'max_mip_lvl': str(scene.max_mip_lvl),
        }
    else:
        attr = {
            'use_mip': 'False'
            }
			
    return etree.Element('scene_params', attr )
#}} azureheaven, 2019-01-23, Adaptive Image Resolution
    
def write_curves(scene):

    curves = scene.cycles_curves

    if curves.use_curves:
        attr = { 
            'use_curves': 'True',
            'minimum_width': str(curves.minimum_width),
            'maximum_width': str(curves.maximum_width),
            'primitive': str(curves.primitive).lower(),
            'shape': str(curves.shape).lower(),
            'resolution': str(curves.resolution),
            'subdivisions': str(curves.subdivisions),
            'use_backfacing': str(not curves.cull_backfacing),
        }
    else:
        attr = {
            'use_curves': 'False'
            }

    return etree.Element('curves', attr )


def write_postprocess(scene, fp, level):

    render = scene.render

    if render.use_compositing and scene.use_nodes and scene.node_tree is not None:

        compositor_node_tree = scene.node_tree
        composite_attr = { 'quality': str(compositor_node_tree.render_quality).lower()
                          , 'chunk_size': str(compositor_node_tree.chunk_size)
                          , 'use_groupnode_buffer': str(compositor_node_tree.use_groupnode_buffer)
                          , 'use_opencl': str(compositor_node_tree.use_opencl) }
        node = write_node_tree( compositor_node_tree, composite_attr, True, True, True)
        if node:
            write(node, fp, level)

    return



def write_film(scene):

    cscene = scene.cycles
    render = scene.render

    mist = scene.world.mist_settings
    attr = {}
    attr = {
        'exposure': str(cscene.film_exposure),
        'filter_type': str(cscene.pixel_filter_type).lower(),
        'filter_width': str(cscene.filter_width),
        'mist_start': str(mist.start),
        'mist_depth': str(mist.depth),
        # use_sample_clamp <- integrator
        # denoising_data_pass <- per pass 'use_denoising'
        # denoising_clean_pass <- per pass 
        # denoising_flags <- per pass
    }

    node = etree.Element('film', attr)

    layer_node = None

    for layer in render.layers:
        layer_cycles = layer.cycles;
        layer_attr = {}
        layer_attr['name'] = str(layer.name)
        if layer.use_pass_z:
            layer_attr['use_pass_z'] = "True"
        if layer.use_pass_mist:
            layer_attr['use_pass_mist'] = "True"
        if layer.use_pass_normal:
            layer_attr['use_pass_normal'] = "True"
        if layer.use_pass_vector:
            layer_attr['use_pass_vector'] = "True"
        if layer.use_pass_uv:
            layer_attr['use_pass_uv'] = "True"
        if layer.use_pass_object_index:
            layer_attr['use_pass_object_index'] = "True"
        if layer.use_pass_material_index:
            layer_attr['use_pass_material_index'] = "True"
        if layer.use_pass_shadow:
            layer_attr['use_pass_shadow'] = "True"
        if layer.use_pass_ambient_occlusion:
            layer_attr['use_pass_ambient_occlusion'] = "True"
        if layer.use_pass_diffuse_direct:
            layer_attr['use_pass_diffuse_direct'] = "True"
        if layer.use_pass_diffuse_indirect:
            layer_attr['use_pass_diffuse_indirect'] = "True"
        if layer.use_pass_diffuse_color:
            layer_attr['use_pass_diffuse_color'] = "True"
        if layer.use_pass_glossy_direct:
            layer_attr['use_pass_glossy_direct'] = "True"
        if layer.use_pass_glossy_indirect:
            layer_attr['use_pass_glossy_indirect'] = "True"
        if layer.use_pass_glossy_color:
            layer_attr['use_pass_glossy_color'] = "True"
        if layer.use_pass_transmission_direct:
            layer_attr['use_pass_transmission_direct'] = "True"
        if layer.use_pass_transmission_indirect:
            layer_attr['use_pass_transmission_indirect'] = "True"
        if layer.use_pass_transmission_color:
            layer_attr['use_pass_transmission_color'] = "True"
        if layer.use_pass_subsurface_direct:
            layer_attr['use_pass_subsurface_direct'] = "True"
        if layer.use_pass_subsurface_indirect:
            layer_attr['use_pass_subsurface_indirect'] = "True"
        if layer.use_pass_subsurface_color:
            layer_attr['use_pass_subsurface_color'] = "True"
        if layer.use_pass_emit:
            layer_attr['use_pass_emit'] = "True"
        if layer.use_pass_environment:
            layer_attr['use_pass_environment'] = "True"
        if layer_cycles.pass_debug_bvh_traversed_nodes:
            layer_attr['eyesight.pass_debug_bvh_traversed_nodes'] = "True"
        if layer_cycles.pass_debug_bvh_traversed_instances:
            layer_attr['eyesight.pass_debug_bvh_traversed_instances'] = "True"
        if layer_cycles.pass_debug_bvh_intersections:
            layer_attr['eyesight.pass_debug_bvh_intersections'] = "True"
        if layer_cycles.pass_debug_ray_bounces:
            layer_attr['eyesight.pass_debug_ray_bounces'] = "True"
        layer_attr['pass_alpha_threshold'] = str(layer.pass_alpha_threshold)

        if layer_cycles.use_denoising:
            layer_attr['eyesight.use_denoising'] = "True"
#{{ robobeg: 2018-05-06
            layer_attr['eyesight.denoising_color_weighting'] = str(layer_cycles.denoising_color_weighting).lower()
#}} robobeg: 2018-05-06
            layer_attr['eyesight.denoising_diffuse_direct'] = str(layer_cycles.denoising_diffuse_direct)
            layer_attr['eyesight.denoising_diffuse_indirect'] = str(layer_cycles.denoising_diffuse_indirect)
            layer_attr['eyesight.denoising_glossy_direct'] = str(layer_cycles.denoising_glossy_direct)
            layer_attr['eyesight.denoising_glossy_indirect'] = str(layer_cycles.denoising_glossy_indirect)
            layer_attr['eyesight.denoising_transmission_direct'] = str(layer_cycles.denoising_transmission_direct)
            layer_attr['eyesight.denoising_transmission_indirect'] = str(layer_cycles.denoising_transmission_indirect)
            layer_attr['eyesight.denoising_subsurface_direct'] = str(layer_cycles.denoising_subsurface_direct)
            layer_attr['eyesight.denoising_subsurface_indirect'] = str(layer_cycles.denoising_subsurface_indirect)
#{{ robobeg: 2018-01-15
            layer_attr['eyesight.denoising_scatter_direct'] = str(layer_cycles.denoising_scatter_direct)
            layer_attr['eyesight.denoising_scatter_indirect'] = str(layer_cycles.denoising_scatter_indirect)
            layer_attr['eyesight.denoising_emission'] = str(layer_cycles.denoising_emission)
            layer_attr['eyesight.denoising_background'] = str(layer_cycles.denoising_background)
            layer_attr['eyesight.denoising_ao'] = str(layer_cycles.denoising_ao)
#}} robobeg: 2018-01-15
            layer_attr['eyesight.denoising_radius'] = str(layer_cycles.denoising_radius)
#{{ robobeg: 2018-05-28
            layer_attr['eyesight.denoising_final_radius'] = str(layer_cycles.denoising_final_radius)
            layer_attr['eyesight.denoising_temporal_radius'] = str(layer_cycles.denoising_temporal_radius)
            layer_attr['eyesight.denoising_final_temporal_radius'] = str(layer_cycles.denoising_final_temporal_radius)
            layer_attr['eyesight.denoising_temporal_factor'] = str(layer_cycles.denoising_temporal_factor)
#}} robobeg: 2018-05-28
#{{ robobeg: 2018-03-13
            #layer_attr['eyesight.denoising_minmax_radius'] = str(layer_cycles.denoising_minmax_radius)
#}} robobeg: 2018-03-13
            layer_attr['eyesight.denoising_strength'] = str(layer_cycles.denoising_strength)
#{{ robobeg: 2018-01-18
            #layer_attr['eyesight.denoising_skip_outlier_check'] = str(layer_cycles.denoising_skip_outlier_check)
            layer_attr['eyesight.denoising_clean_strength'] = str(layer_cycles.denoising_clean_strength)
            layer_attr['eyesight.denoising_ao_strength'] = str(layer_cycles.denoising_ao_strength)
            #layer_attr['eyesight.denoising_skip_clean_outlier_check'] = str(layer_cycles.denoising_skip_clean_outlier_check)
#}} robobeg: 2018-01-18
            layer_attr['eyesight.denoising_feature_strength'] = str(layer_cycles.denoising_feature_strength)
            #layer_attr['eyesight.denoising_shadow_strength'] = str(layer_cycles.denoising_shadow_strength)
            layer_attr['eyesight.denoising_etc_strength'] = str(layer_cycles.denoising_etc_strength)
#{{ robobeg: 2019-09-24, DENOISE EHNAHCE DOF
            layer_attr['eyesight.denoising_dof_radius'] = str(layer_cycles.denoising_dof_radius)
            layer_attr['eyesight.denoising_clean_dof_radius'] = str(layer_cycles.denoising_clean_dof_radius)
            layer_attr['eyesight.denoising_ao_dof_radius'] = str(layer_cycles.denoising_ao_dof_radius)
            layer_attr['eyesight.denoising_etc_dof_radius'] = str(layer_cycles.denoising_etc_dof_radius)
#}} robobeg: 2019-09-24, DENOISE EHNAHCE DOF

            layer_attr['eyesight.denoising_relative_pca'] = str(layer_cycles.denoising_relative_pca)
#{{ robobeg: 2018-01-15
            #layer_attr['eyesight.denoising_shadow_ab'] = str(layer_cycles.denoising_shadow_ab)
            #layer_attr['eyesight.denoising_double'] = str(layer_cycles.denoising_double)
            #layer_attr['eyesight.denoising_both'] = str(layer_cycles.denoising_both)
#}} robobeg: 2018-01-15
            layer_attr['eyesight.denoising_clamp_difference'] = str(layer_cycles.denoising_clamp_difference)
            layer_attr['eyesight.denoising_clean_clamp_difference'] = str(layer_cycles.denoising_clean_clamp_difference)
            layer_attr['eyesight.denoising_ao_clamp_difference'] = str(layer_cycles.denoising_ao_clamp_difference)
            layer_attr['eyesight.denoising_feature_clamp_difference'] = str(layer_cycles.denoising_feature_clamp_difference)
            layer_attr['eyesight.denoising_store_passes'] = str(layer_cycles.denoising_store_passes)
            layer_attr['eyesight.denoising_roughness_threshold'] = str(layer_cycles.denoising_roughness_threshold)
        layer_node = etree.Element('layer', layer_attr )
        #pass_attr = {}
        #for layerpass in layer.passes:
        #    pass_node = etree.Element('pass', { 'name':str(layerpass.name).lower() } )
        #    layer_node.append(pass_node)

    if layer_node is not None:
        node.append(layer_node)
    return node

    
def safe_name(name):
    return name.replace(' ', '_')

def remove_space_from_name(name):
    return name.replace(' ', '')


# from the Node Wrangler, by Barte
def write_node_tree(node_tree, attr_, top_level, compositor=False, recursive=True):
    
    if node_tree is None:
        return None
      
    if attr_ is not None:
        attr = attr_.copy()
    else:
        attr = {}
    
    node_tree2 = node_tree.copy()


    def xlateSocketType(blendertype):
        if blendertype == 'VALUE':
            return 'float'
        elif blendertype == 'INT':
            return 'int'
        elif blendertype == 'BOOLEAN':
            return 'boolean'
        elif blendertype == 'VECTOR':
            return 'vector'
        elif blendertype == 'STRING':
            return 'string'
        elif blendertype == 'RGBA':
            if compositor:
                return 'color4'
            else:
                return 'color'
        elif blendertype == 'SHADER':
            return 'closure'
        else:
            return 'undefined'


    #def xlateSocket(typename, socketname):
    #    for i in xlate:
    #        if i[0]==typename:
    #            for j in i[2]:
    #                if j[0]==socketname:
    #                    return j[1]
    #    return socketname
    
    def xlateType(typename ):
        for i in xlate:
            if i[0]==typename:
                return i[1]
        return typename.lower()
    
    def isConnected(socket, links):
        for link in links:
            if link.from_socket == socket or link.to_socket == socket:
                return True
        return False

    def is_output(node):
        if compositor:
            return node.type in ('COMPOSITE' )
        else:
            return node.type in ('OUTPUT', 'OUTPUT_MATERIAL', 'OUTPUT_WORLD', 'OUTPUT_LAMP' )

    def input_socketIndex(node, socket):
        socketindex=0
        countname=0
        for i in node.inputs:
            if i.name == socket.name:
             countname += 1
             if i==socket:
                socketindex=countname
        if socketindex>0:
            if countname>1:
                return str(socketindex)
            else:
                return ''
        return ''

    def output_socketIndex(node, socket):
        socketindex=0
        countname=0
        for i in node.outputs:
            if i.name == socket.name:
                countname += 1
                if i==socket:
                    socketindex=countname
        if socketindex>0:
            if countname>1:
                return str(socketindex)
        return ''

    #           blender        <--->     cycles
    if compositor:
        xlate = (
                    ("ALPHAOVER", "pp_alphaover", ()),
                    ("BILATERALBLUR", "pp_bilateralblur", ()),
                    ("BLUR", "pp_blur", ()),
                    ("BOKEHBLUR", "pp_bokehblur", ()),
                    ("BOKEHIMAGE", "pp_bokehimage", ()),
                    ("BOXMASK", "pp_boxmask", ()),
                    ("BRIGHTCONTRAST", "pp_brightcontrast", ()),
                    ("CHANNEL_MATTE", "pp_channel_matte", ()),
                    ("CHROMA_MATTE", "pp_chroma_matte", ()),
                    ("COLORBALANCE", "pp_colorbalance", ()),
                    ("COLORCORRECTION", "pp_colorcorrection", ()),
                    ("COLOR_MATTE", "pp_color_matte", ()),
                    ("COLOR_SPILL", "pp_color_spill", ()),
                    ("COMBRGBA", "pp_combrgba", ()),
                    ("COMBHSVA", "pp_combhsva", ()),
                    ("COMBYCCA", "pp_combycca", ()),
                    ("COMBYUVA", "pp_combyuva", ()),
                    ("COMPOSITE", "pp_compositor", ()),
                    ("CORNERPIN", "pp_cornerpin", ()),
                    ("CROP", "pp_crop", ()),
                    ("CURVE_RGB", "pp_color_curve", ()),
                    ("DBLUR", "pp_dblur", ()),
                    ("DEFOCUS", "pp_defocus", ()),
                    ("DESPECKLE", "pp_despeckle", ()),
                    ("DIFF_MATTE", "pp_diff_matte", ()),
                    ("DILATEERODE", "pp_dilateerode", ()),
                    ("DISPLACE", "pp_displace", ()),
                    ("DISTANCE_MATTE", "pp_distance_matte", ()),
                    ("DOUBLEEDGEMASK", "pp_doubleedgemask", ()),
                    ("ELLIPSEMASK", "pp_ellipsemask", ()),
                    ("FILTER", "pp_filter", ()),
                    ("FLIP", "pp_flip", ()),
                    ("GAMMA", "pp_gamma", ()),
                    ("GLARE", "pp_glare", ()),
                    ("GROUP",  "pp_group", ()),
                    ("GROUP_INPUT", "pp_group_input", ()),
                    ("GROUP_OUTPUT", "pp_group_output", ()),
                    ("HUE_SAT", "pp_hue_sat", ()),
                    ("ID_MASK", "pp_id_mask", ()),
					("IMAGE", "pp_image", ()),
                    ("INPAINT", "pp_inpaint", ()),
                    ("INVERT", "pp_invert", ()),
                    ("KEYING", "pp_keying", ()),
                    ("LENSDIST", "pp_lensdist", ()),
                    ("LEVELS", "pp_levels", ()),
                    ("LUMA_MATTE", "pp_luma_matte", ()),
                    ("MAP_RANGE", "pp_map_range", ()),
                    ("MAP_UV", "pp_map_uv", ()),
                    ("MAP_VALUE", "pp_map_value", ()),
                    ("MATH", "pp_math", ()),
                    ("MIX_RGB", "pp_mix", ()),
                    ("NORMAL", "pp_normal", ()),
                    ("NORMALIZE", "pp_normalize", ()),
                    ("OUTPUT_FILE", "pp_output_file", ()),
                    ("PIXELATE", "pp_pixelate", ()),
                    ("PREMULKEY", "pp_premulkey", ()),
                    ("R_LAYERS", "pp_r_layers", ()),
                    ("RGB", "pp_color", ()),
                    ("RGBTOBW", "pp_rgbtobw", ()),
                    ("ROTATE", "pp_rotate", ()),
                    ("SCALE", "pp_scale", ()),
                    ("SEPRGBA", "pp_seprgba", ()),
                    ("SEPHSVA", "pp_sephsva", ()),
                    ("SEPYCCA", "pp_sepycca", ()),
                    ("SEPYUVA", "pp_sepyuva", ()),
                    ("SETALPHA", "pp_setalpha", ()),
                    ("SPLITVIEWER", "pp_splitviewer", ()),
                    ("SUNBEAMS", "pp_sunbeams", ()),
                    ("SWITCH", "pp_switch", ()),
                    ("TONEMAP", "pp_tonemap", ()),
                    ("TIME", "pp_time", ()),
                    ("TRANSFORM", "pp_transform", ()),
                    ("TRANSLATE", "pp_translate", ()),
                    ("VALUE", "pp_value", ()),
                    ("VALTORGB","pp_color_ramp",()),                    
                    ("VECBLUR", "pp_vecblur", ()),
                    ("VECTOR", "pp_vector", ()),
                    ("VIEWER", "pp_viewer", ()),
                    ("ZCOMBINE", "pp_zcombine", ()),
                )
    else:
        xlate = ( 
                    ("ADD_SHADER","add_closure",()),
                    ("AMBIENT_OCCLUSION","ambient_occlusion",()),
                    ("ATTRIBUTE","attribute",()),
                    ("BACKGROUND","background_shader",()),
                    ("BEVEL", "bevel", ()),
                    ("BLACKBODY","blackbody",()),
                    ("BRIGHTCONTRAST","brightness_contrast",()),
                    ("BSDF_ANISOTROPIC","anisotropic_bsdf",()),
                    ("BSDF_DIFFUSE","diffuse_bsdf",()),
                    ("BSDF_GLASS","glass_bsdf",()),
                    ("BSDF_GLOSSY","glossy_bsdf",()),
                    ("BSDF_HAIR","hair_bsdf",()),
                    ("BSDF_PRINCIPLED","principled_bsdf",()),
                    ("BSDF_REFRACTION","refraction_bsdf",()),
                    ("BSDF_TOON","toon_bsdf",()),
                    ("BSDF_TRANSLUCENT","translucent_bsdf",()),
                    ("BSDF_TRANSPARENT","transparent_bsdf",()),
                    ("BSDF_VELVET","velvet_bsdf",()),
                    ("BUMP","bump",()),
                    ("CAMERA","camera_info",()),
                    ("COMBHSV","combine_hsv",()),
                    ("COMBRGB","combine_rgb",()),
                    ("COMBXYZ","combine_xyz",()),
                    ("CURVE_RGB","rgb_curves",()),
                    ("CURVE_VEC","vector_curves",()),
                    ("DISPLACEMENT", "displacement", ()),
                    ("EMISSION","emission",()),
                    ("FRESNEL","fresnel",()),
                    ("GAMMA","gamma",()),
                    ("GROUP",  "group", ()),
                    ("GROUP_INPUT", "group_input", ()),
                    ("GROUP_OUTPUT", "group_output", ()),
                    ("HAIR_INFO","hair_info",()),
                    ("HOLDOUT","holdout",()),
                    ("HUE_SAT","hsv",()),
                    ("INVERT","invert",()),
                    ("LAYER_WEIGHT","layer_weight",()),
                    ("LIGHT_FALLOFF","light_falloff",()),
                    ("LIGHT_PATH","light_path",()),
                    ("MAPPING","mapping",()),
                    ("MATH","math",()),
                    ("MIX_RGB","mix",()),
#{{ robobeg: 2018-06-30
                    ("MIX_VALUE", "mix_value",()),
#}} robobeg: 2018-06-30
                    #("MIX_SHADER",            "mix_closure",(("Shader","closure"),)),
                    ("MIX_SHADER",            "mix_closure",()),
                    ("NEW_GEOMETRY","geometry",()),
                    ("NORMAL","normal",()),
                    ("NORMAL_MAP","normal_map",()),
                    ("OBJECT_INFO","object_info",()),
                    ("OUTPUT_MATERIAL","output",()),
                    ("OUTPUT_LAMP","output",()),
                    ("OUTPUT_WORLD","output",()),
                    ("PARTICLE_INFO","particle_info",()),
                    ("PRINCIPLED_VOLUME", "principled_volume", ()),
#{{ 20180125, azureheaven, PROJECT TO AXIS PLANES
                    ("PROJECT_TO_AXIS_PLANES", "project_to_axis_plane", ()),
#}} 20180125, azureheaven, PROJECT TO AXIS PLANES
                    ("RGB","color",()),
                    ("RGBTOBW","rgb_to_bw",()),
                    ("ROUNDED_EDGE_NORMAL", "rounding_edge_normal", ()),
                    ("SCRIPT", "osl_shader",()),
                    ("SEPHSV","separate_hsv",()),
                    ("SEPRGB","separate_rgb",()),
                    ("SEPXYZ","separate_xyz",()),
                    ("SUBSURFACE_SCATTERING","subsurface_scattering",()),
                    ("TANGENT","tangent",()),
                    ("TEX_BRICK","brick_texture",()),
                    ("TEX_CHECKER","checker_texture",()),
                    ("TEX_COORD","texture_coordinate",()),
                    ("TEX_ENVIRONMENT","environment_texture",()),
                    ("TEX_GRADIENT","gradient_texture",()),
                    ("TEX_IES", "ies_light",()),
                    ("TEX_IMAGE","image_texture",()),
                    ("TEX_MAGIC", "magic_texture",()),
                    ("TEX_MUSGRAVE","musgrave_texture",()),
                    ("TEX_NOISE","noise_texture",()),
                    ("TEX_POINTDENSITY","point_density_texture",()),
                    ("TEX_SKY","sky_texture",()),
                    ("TEX_VORONOI","voronoi_texture",()),
                    ("TEX_WAVE","wave_texture",()),
#{{ 20180123, azureheaven, UV DEGRADATION
                    ("UV_DEGRADATION","uv_degradation",()),
#}} 20180123, azureheaven, UV DEGRADATION
                    ("UVMAP","uvmap",()),
                    ("VALTORGB","rgb_ramp",()),
                    ("VALUE","value",()),
                    ("VECTOR", "vector", ()),              
                    ("VECT_MATH","vector_math",()),
                    ("VECT_TRANSFORM","vector_transform",()),
                    ("VECTOR_DISPLACEMENT", "vector_displacement", ()),
                    ("VOLUME_ABSORPTION","absorption_volume",()),
                    ("VOLUME_SCATTER","scatter_volume",()),
                    ("WAVELENGTH","wavelength",()),
                    ("WIREFRAME","wireframe",()),
#{{ 20180314, azureheaven, SWITCH NODES
                    ("SWITCH_FLOAT","switch_float",()),
                    ("SWITCH_VECTOR","switch_vector",()),
                    ("SWITCH_CLOSURE","switch_closure",()),
#}} 20180314, azureheaven, SWITCH NODES
#{{ azureheaven, 20180404, Bevel Improvement
#                    ("ROUNDING_EDGE","rounding_edge_normals",()),
#}} azureheaven, 20180404, Bevel Improvement
                )

    def shader_node_name(node):
        if not compositor and is_output(node):
            return 'Output'
        #return node.name.replace(' ', '_')
        return node.name				
				
    # nodes, links = get_nodes_links(context)
    nodes, links = node_tree2.nodes, node_tree2.links

    output_nodes = list(filter(is_output, nodes))

    topname = ''
	
    if top_level:
        if not output_nodes:
            return None
        topname = shader_node_name(output_nodes[0]);

    # tag_name is usually 'shader' but could be 'background' for world shaders 
    if compositor:
        attr['name'] = str(topname)
        shader = etree.Element('postprocess', attr )
    else:
        shader = etree.Element('shader', attr )
    
    def input_socket_name(socket, node):
        # TODO don't do this. If it has a space, don't trust there's
        # no other with the same name but with underscores instead of spaces.
        #return xlateSocket(node.type, socket.name.replace(' ', '')) + socketIndex(node, socket)
        name = remove_space_from_name(socket.name)
        index = input_socketIndex(node, socket)
        if index:
            name = name + index
        return name

    def output_socket_name(socket, node):
        # TODO don't do this. If it has a space, don't trust there's
        # no other with the same name but with underscores instead of spaces.
        #return xlateSocket(node.type, socket.name.replace(' ', '')) + socketIndex(node, socket)
        name = remove_space_from_name(socket.name)
        index = output_socketIndex(node, socket)
        if index:
            name = name + index
        return name
    


        
       
    def special_node_attrs(node):
        def image_src(image):
        
            if image is None:
                return {}
        
            path = node.image.filepath_raw
            if path.startswith('//'):
                path = path[2:]
                
            attr = {}

            #if _options['inline_textures']:
            attr = { 'filename': path }
            #else:
            #    import base64
            #    w, h = image.size
            #    image = image.copy()
            #    newimage = bpy.data.images.new('/tmp/cycles_export', width=w, height=h)
            #    newimage.file_format = 'PNG'
            #    newimage.pixels = [pix for pix in image.pixels]
            #    newimage.filepath_raw = '/tmp/cycles_export'
            #    newimage.save()
            #    with open('/tmp/cycles_export', 'rb') as fp:
            #        attr = {
            #            'filename': path,
            #            'inline': base64.b64encode(fp.read()).decode('ascii')
            #        }
            #attr.update( { 'animated' : str(image.image_user.use_auto_refresh), 'use_alpha' : str(image.use_alpha) } )
            return attr
                    
                    
        def get_shader_node_mapping(node):
            attr = { 'tex_mapping.translation' : space_separated_float3(node.translation),
                'tex_mapping.rotation' : space_separated_float3(node.rotation),
                'tex_mapping.scale' : space_separated_float3(node.scale),
                'tex_mapping.type' : str(node.vector_type).lower(),
                'tex_mapping.use_minmax' : str(node.use_min or node.use_max) }
            if node.use_min:
                attr.update( { 'tex_mapping.min' : str(node.use_min) } )
            if node.use_max:
                attr.update( { 'tex_mapping.max' : str(node.use_max) } )
            return attr
                
        def get_tex_mapping(texture_mapping):
            return { 'tex_mapping.translation' : space_separated_float3(texture_mapping.translation),
                'tex_mapping.rotation' : space_separated_float3(texture_mapping.rotation),
                'tex_mapping.scale' : space_separated_float3(texture_mapping.scale),
                'tex_mapping.type' : str(texture_mapping.vector_type).lower(),
                'tex_mapping.x_mapping' : str(texture_mapping.mapping_x).lower(),
                'tex_mapping.y_mapping' : str(texture_mapping.mapping_y).lower(),
                'tex_mapping.z_mapping' : str(texture_mapping.mapping_z).lower() }
        
        # TEX_POINTDENSITY 아직 구현 안 됨

        if compositor:
            if node.type == 'ALPHAOVER':
                return { 'use_premultiply': str(node.use_premultiply),
                        'premul': str(node.premul) }
            if node.type == 'BILATERALBLUR':
                return { 'iterations': str(node.iterations),
                        'sigma_color': str(node.sigma_color),
                        'sigma_space': str(node.sigma_space) }
            elif node.type == 'BLUR':
                return { 'use_variable_size': str(node.use_variable_size),
                        'use_extended_bounds': str(node.use_extended_bounds),
                        'size_x': str(node.size_x),
                        'size_y': str(node.size_y),
                        'use_relative': str(node.use_relative),
                        'aspect_correction': str(node.aspect_correction).lower(),
                        'factor': str(node.factor),
                        'x_percent': str(node.factor_x),
                        'y_percent': str(node.factor_y),
                        'filter_type': str(node.filter_type).lower(),
                        'use_bokeh': str(node.use_bokeh),
                        'use_gamma_correction': str(node.use_gamma_correction) }
            elif node.type == 'BOKEHBLUR':
                return { 'use_variable_size': str(node.use_variable_size),
                        'use_extended_bounds': str(node.use_extended_bounds),
                        'blur_max': str(node.blur_max) }
            elif node.type == 'BOKEHIMAGE':
                return { 'angle_deg': str(node.angle *  180.0 / math.pi),
                        'flaps': str(node.flaps),
                        'rounding': str(node.rounding),
                        'catadioptric': str(node.catadioptric),
                        'shift': str(node.shift) }
            elif node.type == 'BOXMASK':
                return { 
                        'mask_type': str(node.mask_type).lower(),
                        'x': str(node.x),
                        'y': str(node.y),
                        'width': str(node.width),
                        'height': str(node.height),
                        'rotation_deg':str(node.rotation  *  180.0 / math.pi),
                    }
            elif node.type == 'BRIGHTCONTRAST':
                return { 'use_premultiply': str(node.use_premultiply) }
            elif node.type == 'CHANNEL_MATTE':
                return { 'color_space_enum': str(node.color_space_enum).lower(),
                        'matte_channel': str(node.matte_channel).lower(),
                        'limit_method': str(node.limit_method).lower(),
                        'limit_channel': str(node.limit_channel).lower(),
                        'limit_max': str(node.limit_max),
                        'limit_min': str(node.limit_min) }
            elif node.type == 'CHROMA_MATTE':
                return { 'tolerance_deg': str(node.tolerance *  180.0 / math.pi),
                        'threshold_deg': str(node.threshold *  180.0 / math.pi ),
                        'lift': str(node.lift),
                        'gain': str(node.gain),
                        'shadow_adjust': str(node.shadow_adjust) }
            elif node.type == 'COLORBALANCE':
                return { 'correction_method': str(node.correction_method).lower(),
                        'lift': space_separated_float3(node.lift),
                        'gamma': space_separated_float3(node.gamma),
                        'gain': space_separated_float3(node.gain),
                        'offset': space_separated_float3(node.offset),
                        'power': space_separated_float3(node.power),
                        'slope': space_separated_float3(node.slope),
                        'offset_basis': str(node.offset_basis) }
            elif node.type == 'COLORCORRECTION':
                return { 'red': str(node.red),
                        'green': str(node.green),
                        'blue': str(node.blue),
                        'midtones_start': str(node.midtones_start),
                        'midtones_end': str(node.midtones_end),
                        'master.saturation': str(node.master_saturation),
                        'master.contrast': str(node.master_contrast),
                        'master.gamma': str(node.master_gamma),
                        'master.gain': str(node.master_gain),
                        'master.lift': str(node.master_lift),
                        'shadows.saturation': str(node.shadows_saturation),
                        'shadows.contrast': str(node.shadows_contrast),
                        'shadows.gamma': str(node.shadows_gamma),
                        'shadows.gain': str(node.shadows_gain),
                        'shadows.lift': str(node.shadows_lift),
                        'midtones.saturation': str(node.midtones_saturation),
                        'midtones.contrast': str(node.midtones_contrast),
                        'midtones.gamma': str(node.midtones_gamma),
                        'midtones.gain': str(node.midtones_gain),
                        'midtones.lift': str(node.midtones_lift),
                        'highlights.saturation': str(node.highlights_saturation),
                        'highlights.contrast': str(node.highlights_contrast),
                        'highlights.gamma': str(node.highlights_gamma),
                        'highlights.gain': str(node.highlights_gain),
                        'highlights.lift': str(node.highlights_lift) }
            elif node.type == 'COLOR_MATTE':
                return { 'color_hue': str(node.color_hue),
                        'color_saturation': str(node.color_saturation),
                        'color_value': str(node.color_value) }
            elif node.type == 'COLOR_SPILL':
                return { 'channel': str(node.channel).lower(),
                        'limit_method': str(node.limit_method).lower(), 
                        'limit_channel': str(node.limit_channel).lower(),
                        'ratio': str(node.ratio),
                        'use_unspill': str(node.use_unspill),
                        'unspill_red': str(node.unspill_red),
                        'unspill_green': str(node.unspill_green),
                        'unspill_blue': str(node.unspill_blue) }
#          elif node.type == "COMBRGBA":
#                return {}
#          elif node.type == "COMBHSVA":
#                return {}
            elif node.type == "COMBYCCA":
                return { 'mode': str(node.mode).lower() }
#          elif node.type == "COMBYUVA":
#                return {}
            elif node.type == 'COMPOSITE':
                return { 'use_alpha': str(node.use_alpha) }
#          elif node.type == "CORNERPIN":
#                return {}
            elif node.type == 'CROP':
                return { 'use_crop_size': str(node.use_crop_size),
                        'relative': str(node.relative),
                        'min_x': str(node.min_x),
                        'max_x': str(node.max_x),
                        'min_y': str(node.min_y),
                        'max_y': str(node.max_y),
                        'rel_min_x': str(node.rel_min_x),
                        'rel_max_x': str(node.rel_max_x),
                        'rel_min_y': str(node.rel_min_y),
                        'rel_max_y': str(node.rel_max_y) }
            elif node.type == 'CURVE_RGB':
                return { 'curves': space_separated_curvemapping_to_array( node.mapping, RAMP_TABLE_SIZE(), 4 )
                        , 'min_x': str(node.mapping.clip_min_x)
                        , 'max_x': str(node.mapping.clip_max_x)
                        , 'min_y': str(node.mapping.clip_min_y)
                        , 'max_y': str(node.mapping.clip_max_y) 
                        , 'use_clip': str(node.mapping.use_clip) }
            elif node.type == 'DBLUR':
                return { 'iterations': str(node.iterations),
                        'use_wrap': str(node.use_wrap),
                        'center_x': str(node.center_x),
                        'center_y': str(node.center_y),
                        'distance': str(node.distance),
                        'angle_deg': str(node.angle *  180.0 / math.pi),
                        'spin_deg': str(node.spin  *  180.0 / math.pi),
                        'zoom': str(node.zoom) }
            elif node.type == 'DEFOCUS':
                return { 'bokeh': str(node.bokeh).lower(),
                        'angle_deg': str( node.angle * 180.0 / math.pi),
                        'f_stop': str(node.f_stop),
                        'blur_max': str(node.blur_max),
                        'threshold': str(node.threshold),
                        'use_preview': str(node.use_preview),
                        'use_zbuffer': str(node.use_zbuffer),
                        'z_scale': str(node.z_scale) }
            elif node.type == 'DESPECKLE':
                return { 'threshold': str(node.threshold),
                        'threshold_neighbor': str(node.threshold_neighbor) }
            elif node.type == 'DIFF_MATTE':
                return { 'tolerance': str(node.tolerance),
                        'falloff': str(node.falloff) }
            elif node.type == 'DILATEERODE':
                return { 'mode': str(node.mode).lower(),
                        'distance': str(node.distance),
                        'edge': str(node.edge),
                        'falloff': str(node.falloff).lower() }
#          elif node.type == "DISPLACE":
#                return {}
            elif node.type == 'DISTANCE_MATTE':
                return { 'channel': str(node.channel).lower(),
                        'tolerance': str(node.tolerance),
                        'falloff': str(node.falloff) }
            elif node.type == 'DOUBLEEDGEMASK':
                return { 'inner_mode': str(node.inner_mode).lower(),
                        'edge_mode': str(node.edge_mode).lower() }
            elif node.type == 'ELLIPSEMASK':
                return { 
                        'mask_type': str(node.mask_type).lower(),
                        'x': str(node.x),
                        'y': str(node.y),
                        'width': str(node.width),
                        'height': str(node.height),
                        'rotation_deg':str(node.rotation  *  180.0 / math.pi),
                    }
            elif node.type == 'FILTER':
                return { 'filter_type': str(node.filter_type).lower() }
            elif node.type == 'FLIP':
                return { 'axis': str(node.axis).lower() }
#          elif node.type == "GAMMA":
#                return {}
            elif node.type == 'GLARE':
                return { 'glare_type': str(node.glare_type).lower(),
                        'quality': str(node.quality).lower(),
                        'iterations': str(node.iterations),
                        'color_modulation': str(node.color_modulation),
                        'mix': str(node.mix),
                        'threshold': str(node.threshold),
                        'streaks': str(node.streaks),
                        'angle_offset_deg': str(node.angle_offset *  180.0 / math.pi),
                        'fade': str(node.fade),
                        'use_rotate_45': str(node.use_rotate_45),
                        'size': str(node.size) }
#          elif node.type == "HUE_SAT":
#                return {}
            elif node.type == 'ID_MASK':
                return { 'index': str(node.index)
                        , 'use_antialiasing': str(node.antialiasing) }
            elif node.type == 'IMAGE':
                attr = image_src(node.image)
                attr.update( {'use_straight_alpha_output': str(node.use_straight_alpha_output) } )
                return attr
            elif node.type == 'INPAINT':
                return { 'distance': str(node.distance) }
            elif node.type == 'INVERT':
                return { 'invert_rgb': str(node.invert_rgb),
                        'invert_alpha': str(node.invert_alpha) }
            elif node.type == 'KEYING':
                return { 'screen_balance': str(node.screen_balance)
                        , 'despill_factor': str(node.despill_factor)
                        , 'despill_balance': str(node.despill_balance)
                        , 'edge_kernel_radius': str(node.edge_kernel_radius)
                        , 'edge_kernel_tolerance': str(node.edge_kernel_tolerance)
                        , 'clip_black': str(node.clip_black)
                        , 'clip_white': str(node.clip_white)
                        , 'dilate_distance': str(node.dilate_distance)
                        , 'feather_distance': str(node.feather_distance)
                        , 'feather_falloff': str(node.feather_falloff)
                        , 'blur_pre': str(node.blur_pre)
                        , 'blur_post': str(node.blur_post) }
            elif node.type == 'LENSDIST':
                return { 'use_projector': str(node.use_projector),
                        'use_jitter': str(node.use_jitter),
                        'use_fit': str(node.use_fit) }
            elif node.type == 'LEVELS':
                return { 'channel': str(node.channel).lower() }
            elif node.type == 'LUMA_MATTE':
                return { 'limit_max': str(node.limit_max),
                        'limit_min': str(node.limit_min) }
            elif node.type == 'MAP_RANGE':
                return { 'use_clamp': str(node.use_clamp) }
            elif node.type == 'MAP_UV':
                return { 'alpha': str(node.alpha) }
            elif node.type == 'MAP_VALUE':
                attr = { 'offset': str(node.offset[0]),
                        'size': str(node.size[0]),
                        'use_min': str(node.use_min),
                        'use_max': str(node.use_max) }
                if node.use_min:
                    attr['min'] = str(node.min)
                if node.use_max:
                    attr['max'] = str(node.max)
                return attr

            elif node.type == 'MATH':
                return { 'operation': str(node.operation).lower(),
                         'use_clamp': str(node.use_clamp) }
            elif node.type == 'MIX_RGB':
                return { 'blend_type': str(node.blend_type).lower()
                        , 'use_alpha': str(node.use_alpha)
                        , 'use_clamp': str(node.use_clamp) }
            elif node.type == 'NORMAL':
                return { 'normal_out': space_separated_float3( node.outputs['Normal Out'].default_value ) }
#          elif node.type == "NORMALIZE":
#                return {}
#          elif node.type == "OUTPUT_FILE":
#                return {}
#          elif node.type == "PIXELATE":
#                return {}
            elif node.type == 'PREMULKEY':
                return { 'mapping': str(node.mapping).lower() }
            elif node.type == 'RGB':
                return { 'default_value': space_separated_float4( node.outputs['RGBA'].default_value ) }
#          elif node.type == "RGBTOBW":
#                return {}
            elif node.type == 'ROTATE':
                return { 'filter_type': str(node.filter_type).lower() }
            elif node.type == 'SCALE':
                return { 'space': str(node.space).lower(),
                        'frame_method': str(node.frame_method).lower(),
                        'offset_x': str(node.offset_x),
                        'offset_y': str(node.offset_y),
                    }
#          elif node.type == "SEPRGBA":
#                return {}
#          elif node.type == "SEPHSVA":
#                return {}
            elif node.type == "SEPYCCA":
                return { 'mode': str(node.mode).lower() }
#          elif node.type == "SEPYUVA":
#                return {}
#          elif node.type == "SETALPHA":
#                return {}
#          elif node.type == "SPLITVIEWER":
#                return {}
            elif node.type == 'SUNBEAMS':
                return { 'source': space_separated_float2(node.source),
                        'ray_length': str(node.ray_length) }
            elif node.type == 'SWITCH':
                return { 'check': str(node.check) }
#          elif node.type == "TIME":
#                return {}
            elif node.type == 'TONEMAP':
                return { 'tonemap_type': str(node.tonemap_type).lower(),
                        'key': str(node.key),
                        'offset': str(node.offset),
                        'gamma': str(node.gamma),
                        'intensity': str(node.intensity),
                        'contrast': str(node.contrast),
                        'adaptation': str(node.adaptation),
                        'correction': str(node.correction),
                    }
            elif node.type == 'TRANSFORM':
                return { 'filter_type': str(node.filter_type).lower() }
            elif node.type == 'TRANSLATE':
                return { 'use_relative': str(node.use_relative),
                        'wrap_axis': str(node.wrap_axis).lower() }

            elif node.type == 'VALUE':
                return { 'default_value': str(node.outputs['Value'].default_value) }
            elif node.type == 'VALTORGB':
                return map_colorramp_to_array(node.color_ramp, RAMP_TABLE_SIZE(), False)                
            elif node.type == 'VECBLUR':
                return { 'samples': str(node.samples),
                        'speed_max': str(node.speed_max),
                        'speed_min': str(node.speed_min),
                        'factor': str(node.factor),
                        'use_curved': str(node.use_curved) }
            elif node.type == 'VECTOR':
                return { 'default_value': space_separated_float3(node.outputs['Value'].default_value) }
#          elif node.type == "VIEWER":
#                return {}
            elif node.type == 'ZCOMBINE':
                return { 'use_alpha': str(node.use_alpha),
                        'use_antialias_z': str(node.use_antialias_z) }
            else:
                return {}
        else:
#{{ robobeg: 2019-10-07, UPDATE AMBIENT OCCLUSION NODE
            if node.type == 'AMBIENT_OCCLUSION':
                return { 'samples': str(node.samples), 'inside': str(node.inside).lower(), 'only_local': str(node.only_local).lower() }
#}} robobeg: 2019-10-07, UPDATE AMBIENT OCCLUSION NODE
            elif node.type == 'BEVEL':
                return { 'samples': str(node.samples) }
            elif node.type == 'CURVE_RGB':
                return map_curvemapping_color_to_array( node.mapping, RAMP_TABLE_SIZE(), True)
            elif node.type == 'CURVE_VEC':
                return map_curvemapping_color_to_array( node.mapping, RAMP_TABLE_SIZE(), False)
            elif node.type == 'VALTORGB':
                return map_colorramp_to_array(node.color_ramp, RAMP_TABLE_SIZE(), True)
            elif node.type == 'DISPLACEMENT':
                return { 'space': str(node.space).lower() }
            elif node.type == 'MIX_RGB':
                return { 'type' : str(node.blend_type).lower(), 'use_clamp' : str(node.use_clamp) }
            elif node.type == 'MIX_VALUE':
                return { 'type' : str(node.blend_type).lower(), 'use_clamp' : str(node.use_clamp) }            
            elif node.type == 'MATH':
                return { 'type' : str(node.operation).lower(), 'use_clamp': str(node.use_clamp) }
            elif node.type == 'VECT_MATH':
                return { 'type' : str(node.operation).lower() }
            elif node.type == 'VECT_TRANSFORM':
                return { 'type' : str(node.vector_type).lower(), 'convert_from' : str(node.convert_from).lower(), 'convert_to' : str(node.convert_to).lower() }
            elif node.type == 'VECTOR_DISPLACEMENT':
                return { 'space' : str(node.space).lower() }
            elif node.type == 'NORMAL':
                return { 'direction' : space_separated_float3( node.outputs['Normal'].default_value[:3] ) }
            elif node.type == 'MAPPING':
                return get_shader_node_mapping(node)
            elif node.type == 'ATTRIBUTE':
                return { 'attribute' : str(node.attribute_name) }
            elif node.type == 'BSDF_ANISOTROPIC' or node.type == 'BSDF_GLOSSY' or node.type == 'BSDF_GLASS' or node.type == 'BSDF_REFRACTION':
                return { 'distribution' : str(node.distribution).lower() }
            elif node.type == 'BSDF_PRINCIPLED':
                return { 'distribution' : str(node.distribution).lower(), 'subsurface_method': str(node.subsurface_method).lower() }
            elif node.type == 'SUBSURFACE_SCATTERING':
                return { 'falloff' : str(node.falloff).lower() }
            elif node.type == 'BSDF_TOON' or node.type == 'BSDF_HAIR':
                return { 'component' : str(node.component).lower() }
            elif node.type == 'WIREFRAME':
                return { 'use_pixel_size' : str(node.use_pixel_size) }
            elif node.type == 'BUMP':
                return { 'invert' : str(node.invert) 
#{{ 20180202, azureheaven, SCRATCH CONTROL
						, 'enable' : str(node.enable)
#}} 20180202, azureheaven, SCRATCH CONTROL
				}
            elif node.type == 'TEX_IES':
                return { 'filepath' : node.ies.filepath }
            elif node.type == 'TEX_IMAGE':
                attr = image_src(node.image)
                attr.update({ 'color_space' : str(node.color_space).lower(), 'projection' : str(node.projection).lower(), 'projection_blend' : str(node.projection_blend), 'interpolation' : str(node.interpolation).lower(), 'extension' : str(node.extension).lower() })
#{{ azureheaven : 2019-01-23, Adaptive Image Resolution
                attr.update({ 'texel_per_pixel' : str(node.texel_per_pixel), 'max_mip_lvl' : str(node.max_mip_lvl) })
#}} azureheaven : 2019-01-23, Adaptive Image Resolution
                attr.update(get_tex_mapping(node.texture_mapping))
                return attr
            elif node.type == 'TEX_ENVIRONMENT':
                attr = image_src(node.image)
                attr.update({ 'color_space' : str(node.color_space).lower(), 'projection' : str(node.projection).lower(), 'interpolation' : str(node.interpolation).lower()})
                attr.update(get_tex_mapping(node.texture_mapping))
                return attr
            elif node.type == 'TEX_GRADIENT':
                attr = { 'type': str(node.gradient_type).lower() }
                attr.update(get_tex_mapping(node.texture_mapping))
                return attr
            elif node.type == 'TEX_MAGIC':
                attr = { 'depth': str(node.turbulence_depth) }
                attr.update(get_tex_mapping(node.texture_mapping))
                return attr
            elif node.type == 'TEX_WAVE':
                attr = { 'type' : str(node.wave_type).lower(), 'profile' : str(node.wave_profile).lower() }
                attr.update(get_tex_mapping(node.texture_mapping))
                return attr
            elif node.type == 'TEX_CHECKER' or node.type == 'TEX_NOISE':
                return get_tex_mapping(node.texture_mapping)
            elif node.type == 'TEX_BRICK':
                attr = { 'offset' : str(node.offset), 'offset_frequency' : str(node.offset_frequency), 'squash': str(node.squash), 'sqash_frequency':str(node.squash_frequency) }
                attr.update(get_tex_mapping(node.texture_mapping))
                return attr
            elif node.type == 'TEX_MUSGRAVE':
                attr = { 'type': str(node.musgrave_type).lower()}
                attr.update(get_tex_mapping(node.texture_mapping))
                return attr
            elif node.type == 'TEX_COORD':
                attr = { 'from_dupli': str(node.from_dupli), 'use_transform': str(node.object is not None) }
                if node.object is not None:
                    attr.update(  { 'obj_tfm': space_separated_matrix(node.object.matrix_world) } )
            elif node.type == 'TEX_SKY':
                attr = { 'type': str(node.sky_type).lower(), 'sun_direction': space_separated_float3(node.sun_direction), 'turbidity': str(node.turbidity), 'ground_albedo': str(node.ground_albedo) }
                attr.update(get_tex_mapping(node.texture_mapping))
                return attr
            elif node.type == 'TEX_VORONOI':
                return { 'coloring': str(node.coloring).lower() }
            elif node.type == 'NORMAL_MAP':
                return { 'space': str(node.space).lower(), 'attribute':str(node.uv_map) }
            elif node.type == 'TANGENT':
                return { 'direction_type':str(node.direction_type).lower(), 'axis':str(node.axis).lower(), 'attribute':str(node.uv_map)}
            elif node.type == 'UVMAP':
                return { 'attribute': str(node.uv_map), 'from_dupli': str(node.from_dupli)}
            elif node.type == 'RGB':
                return { 'value': space_separated_float3( node.outputs['Color'].default_value[:3] ) }
            elif node.type == 'VALUE':
                return { 'value': str(node.outputs['Value'].default_value) }
            elif node.type == 'VECTOR':
                return { 'value': space_separated_float3( node.outputs['Vector'].default_value[:3] ) }
#{{ 20180123, azureheaven, UV DEGRADATION
            #elif node.type == 'UV_DEGRADATION':
            #    return { 'enable' : str(node.enable) }
#}} 20180123, azureheaven, UV DEGRADATION
#{{ 20180314, azureheaven, SWITCH NODES
            elif node.type == 'SWITCH_FLOAT':
                return { 'enable' : str(node.enable) }
            elif node.type == 'SWITCH_VECTOR':
                return { 'enable' : str(node.enable) }
            elif node.type == 'SWITCH_CLOSURE':
                return { 'enable' : str(node.enable) }
#}} 20180314, azureheaven, SWITCH NODES
#{{ azureheaven, 20180404, Bevel Improvement
            elif node.type == 'ROUNDING_EDGE_NORMAL':
                return { 'enable' : str(node.enable) }
#}} azureheaven, 20180404, Bevel Improvement

            return {}

    connect_later = []

    input_counter = 0
    for node in nodes:
        if (not compositor) and node in output_nodes:
            continue
			
        if node.type == 'FRAME':
            continue
        
        node_attrs = { 'name': shader_node_name(node) }
        node_name = xlateType(node.type)

        node_attrs.update(special_node_attrs(node))

        if (not recursive) and node.type == 'GROUP' and node.node_tree is not None:
            node_attrs['group_name'] = node.node_tree.name

        snode = etree.Element(node_name, node_attrs)

        if node.type != 'GROUP' or node.node_tree is not None:
            for input in node.inputs:
                if node.type != 'GROUP' and ( isConnected(input,links) or not hasattr(input,'default_value') ):
                    continue
                input_socket = input_socket_name(input, node=node)
                xmlsockattr = { 'name': input_socket, 'type': xlateSocketType(input.type) }
                if not isConnected(input, links) and hasattr(input,'default_value'):
                    if input.type == 'VALUE':
                        xmlsockattr['value'] = '%f' % input.default_value;
                    elif input.type == 'INT':
                        xmlsockattr['value'] = '%d' % input.default_value;
                    elif input.type == 'BOOLEAN':
                        xmlsockattr['value'] = str(input.default_value);
                    elif input.type == 'VECTOR':
                        xmlsockattr['value'] = space_separated_float3( input.default_value );
                    elif input.type == 'STRING':
                        xmlsockattr['value'] = str(input.default_value);
                    elif input.type == 'RGBA':
                        if compositor:
                            xmlsockattr['value'] = space_separated_float4( input.default_value );
                        else:
                            xmlsockattr['value'] = space_separated_float3( input.default_value[:3] );
                    else:
                        print('TODO: unsupported default_value for socket of type: %s' % input.type);
                        print('(node %s, socket %s)' % (node.name, input.name))
                        continue
                xmlsocketnode = etree.Element('input',xmlsockattr )
                snode.append(xmlsocketnode)
            if node.type == 'GROUP':
                for output in node.outputs:
                    output_socket = output_socket_name(output, node=node)
                    xmlsocketnode = etree.Element('output', { 'name': output_socket, 'type': xlateSocketType(output.type) } )
                    snode.append(xmlsocketnode)
                if recursive:
                    xmlsubnode = write_node_tree(node.node_tree, {}, False, compositor, recursive)
                    if xmlsubnode is not None:
                        snode.append(xmlsubnode)

        shader.append(snode)


    for link in links:
        from_node = shader_node_name(link.from_node)
        to_node = shader_node_name(link.to_node)

        from_socket = output_socket_name(link.from_socket, node=link.from_node)
        to_socket = input_socket_name(link.to_socket, node=link.to_node)

        shader.append(etree.Element('connect', {
            #'from': '%s %s' % (from_node, from_socket.replace(' ', '_')),
            #'to': '%s %s' % (to_node, to_socket.replace(' ', '_')),

            # uncomment to be compatible with the new proposed syntax for defining nodes
            'from_node': from_node,
            'to_node': to_node,
            'from_socket': from_socket,
            'to_socket': to_socket
        }))

    for fn, fs, tn, ts in connect_later:
        from_node = fn
        to_node = shader_node_name(tn)

        from_socket = fs
        to_socket = input_socket_name(ts, node=tn)

        shader.append(etree.Element('connect', {
            #'from': '%s %s' % (from_node, from_socket.replace(' ', '_')),
            #'to': '%s %s' % (to_node, to_socket.replace(' ', '_')),

            # uncomment to be compatible with the new proposed syntax for defining nodes
            'from_node': from_node,
            'to_node': to_node,
            'from_socket': from_socket,
            'to_socket': to_socket
        }))


    return shader


def gen_object_visiblity_attr(object):
    return { 
        'cvisibility.camera': str(object.cycles_visibility.camera),
        'cvisibility.diffuse': str(object.cycles_visibility.diffuse),
        'cvisibility.glossy': str(object.cycles_visibility.glossy),
        'cvisibility.transmission': str(object.cycles_visibility.transmission),
        'cvisibility.shadow': str(object.cycles_visibility.shadow),
        'cvisibility.scatter': str(object.cycles_visibility.scatter),
    }

def gen_world_visiblity_attr(world):
    return { 
        'cvisibility.camera': str(world.cycles_visibility.camera),
        'cvisibility.diffuse': str(world.cycles_visibility.diffuse),
        'cvisibility.glossy': str(world.cycles_visibility.glossy),
        'cvisibility.transmission': str(world.cycles_visibility.transmission),
        'cvisibility.scatter': str(world.cycles_visibility.scatter),
    }

    
    
def write_light(scene, object):
    # TODO export light's shader here? Where?

    if object is None or object.data is None:
        return None
        
    light = object.data
    attr = {}
    
    #attr['name'] = safe_name(object.name)
    attr['name'] = object.name

    if light.type == 'POINT':
        attr['type'] = 'point'
        attr['size'] = str(light.shadow_soft_size)
        attr['visual_size'] = str(light.visual_size)
    elif light.type == 'SPOT':
        attr['type'] = 'spot'
        attr['size'] = str(light.shadow_soft_size)
        attr['spot_angle_deg'] = str(light.spot_size * 180.0 / math.pi)
        attr['spot_smooth'] = str(light.spot_blend)
        attr['visual_size'] = str(light.visual_size)
    elif light.type == 'HEMI':
        attr['type'] = 'ambient'
        attr['size'] = '0'
    elif light.type == 'SUN':
        attr['type'] = 'distant'
        attr['size'] = str(light.shadow_soft_size)
    elif light.type == 'AREA':
        attr['type'] = 'area'
        attr['size'] = str(light.size)
        if light.shape == 'RECTANGLE':
            attr['use_size_y'] = 'True'        
            attr['size_y'] = str(light.size_y)
        else:
            attr['use_size_y'] = 'False'
    else:
        return None
              
    attr['cast_shadow'] = str(light.cycles.cast_shadow)
    attr['use_mis'] = str(light.cycles.use_multiple_importance_sampling)
    attr['max_bounces'] = str(light.cycles.max_bounces)
    samples = light.cycles.samples
    attr['samples'] = str((samples * samples) if scene.cycles.use_square_samples else samples)    

#{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    ocycles = object.cycles
    attr['material_scale'] = str(ocycles.material_scale)
#}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR

    attr.update( gen_object_visiblity_attr(object) )

    use_shader = light.use_nodes == True and light.node_tree is not None
    if use_shader == False:
        attr['color'] = space_separated_float3(light.color)

    light_node = etree.Element('light', attr)

    if use_shader == True:
        shader_node = write_node_tree(light.node_tree, {}, True, False, True)
        if shader_node is not None:
            light_node.append( shader_node )

    return light_node

#def write_mesh(object, scene):
#    mesh = object.to_mesh(scene, True, 'PREVIEW')

    # generate mesh node
#    nverts = ""
#    verts = ""

#    P = ' '.join(space_separated_float3(v.co) for v in mesh.vertices)

#    for i, f in enumerate(mesh.tessfaces):
#        nverts += str(len(f.vertices)) + " "

#        for v in f.vertices:
#            verts += str(v) + " "

#        verts += " "

#    return etree.Element('mesh', attrib={'nverts': nverts, 'verts': verts, 'P': P})

    
def write_mesh(object, material_set):

    if object is None or object.data is None:
        return None
              
    ocycles = object.cycles              
    mesh = object.data
    attr = {}
    
    #attr['name'] = safe_name(object.name)
    attr['name'] = object.name
    #attr['mesh_name'] = safe_name(mesh.name)
    attr['mesh_name'] = mesh.name
       
    attr['is_shadow_catcher'] = str(ocycles.is_shadow_catcher)
#{{ robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
    attr['refine_terminator'] = str(ocycles.refine_terminator)
#}} robobeg: 2019-09-19, TERMINATOR PROBLEM REFINEMENT
#{{ robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    attr['material_scale'] = str(ocycles.material_scale)
    attr['ao_scale'] = str(ocycles.ao_scale)
    attr['overlap_tolerant'] = str(ocycles.overlap_tolerant)
#}} robobeg: 2019-10-25, MATERIAL SCALE FACTOR
    attr['pass_id'] = str(object.pass_index)
    # motion_steps
 #{{ robobeg: 2018-05-11
    attr['motion_steps'] = str(ocycles.motion_steps)
#}} robobeg: 2018-05-11

 
    attr.update( gen_object_visiblity_attr(object) )  

#    mesh = object.to_mesh(scene, True, 'PREVIEW')
    #return etree.Element('mesh', attrib={'nverts': nverts, 'verts': verts, 'P': P})
    node = etree.Element('mesh', attr)   
    
    for material_slot in object.material_slots:
        if material_slot is None or material_slot.material is None:
            raise Exception("object %s has invalid materials" % object.name)
        material = material_slot.material
        if not material.name in material_set:
            raise Exception("object %s has an undefined material %s" % ( object.name, material.name) )
        material_node = etree.Element('material', { 'name': str(material.name) })
        node.append(material_node)
 
    return node

def space_separated_float2(coords):
    float2 = list(map(str, coords))
    assert len(float3) == 2, 'tried to serialize %r into a float2' % float2
    return ' '.join(float2)

def space_separated_float3(coords):
    float3 = list(map(str, coords))
    assert len(float3) == 3, 'tried to serialize %r into a float3' % float3
    return ' '.join(float3)

def space_separated_float4(coords):
    float4 = list(map(str, coords))
    assert len(float4) == 4, 'tried to serialize %r into a float4' % float4
    return ' '.join(float4)

def space_separated_matrix(matrix):
    return ' '.join(space_separated_float4(row) + ' ' for row in matrix)


def space_separated_curvemapping_to_array(cumap, table_size, components):
    cumap.update()
    curve_values = list(  cumap.curves[ i % components ].evaluate( (i/components) / (table_size-1) )  for i in range(table_size * components ))
    table = list( map(str, curve_values ) )
    return ' '.join(table)


def curvemap_minmax_curve( curve ):
    return curve.points[0].location[0], curve.points[len(curve.points)-1].location[0]
    
def cumapping_minmax(cumap, rgb_curve):
    num_curves = 4 if rgb_curve else 3
    min_x, max_x = curvemap_minmax_curve( cumap.curves[0] )
    for i in range(1, num_curves):
        mn, mx = curvemap_minmax_curve( cumap.curves[i] )
        min_x = min( min_x, mn )
        max_x = max( max_x, mx )
    return min_x, max_x
   
    
def map_curvemapping_color_to_array(cumap, table_size, rgb_curve):
    cumap.update()
    min_x, max_x = cumapping_minmax(cumap, rgb_curve)
    range_x = max_x - min_x
    
    attr = {}
    attr['min_x'] = str(min_x)
    attr['max_x'] = str(max_x)
    
    mapR = cumap.curves[0]
    mapG = cumap.curves[1]
    mapB = cumap.curves[2]
    curve_values = []
    if rgb_curve:
        mapI = cumap.curves[3]
        for i in range(0, table_size):
            t = min_x + float(i)/float(table_size-1) * range_x
            mt = mapI.evaluate(t)
            curve_values.append( mapR.evaluate(mt) )
            curve_values.append( mapG.evaluate(mt) )
            curve_values.append( mapB.evaluate(mt) )
    else:
        for i in range(0, table_size):
            t = min_x + float(i)/float(table_size-1) * range_x
            curve_values.append( mapR.evaluate(t) )
            curve_values.append( mapG.evaluate(t) )
            curve_values.append( mapB.evaluate(t) )
    
    attr['curves'] = ' '.join(list( map(str, curve_values ) ))
    return attr

def map_colorramp_to_array(ramp, table_size, sep_alpha):

    color_values = []
    alpha_values = []
    attr = {}    
    
    for i in range(0, table_size):
        color = ramp.evaluate( float(i)/float(table_size-1) )
        color_values.append( color[0] )
        color_values.append( color[1] )
        color_values.append( color[2] )
        if sep_alpha:
            alpha_values.append( color[3] )
        else:
            color_values.append( color[3] )
    
    attr['ramp'] = ' '.join(list( map(str, color_values) ))
    if sep_alpha:
        attr['ramp_alpha'] = ' '.join(list( map(str, alpha_values) ))
    attr['interpolate'] = str( ramp.interpolation != 'CONSTANT' )
    return attr
    

def indent(elem, level=0):
    i = "\n" + level*"  "
    if len(elem):
        if not elem.text or not elem.text.strip():
            elem.text = i + " "
        if not elem.tail or not elem.tail.strip():
            elem.tail = i
        for elem in elem:
            indent(elem, level+1)
        if not elem.tail or not elem.tail.strip():
            elem.tail = i
    else:
        if level and (not elem.tail or not elem.tail.strip()):
            elem.tail = i    
    
def write(node, fp, level):

    if node is None:
        return
    # strip(node)
    
    indent(node, level)        
    
    s = etree.tostring(node, encoding='unicode')
    # s = dom.parseString(s).toprettyxml()

    fp.write(s)
    fp.write('\n')
    fp.flush()

