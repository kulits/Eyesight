import bpy
cycles = bpy.context.scene.cycles

cycles.max_bounces = 8
#cycles.min_bounces = 3
cycles.caustics_reflective = False
cycles.caustics_refractive = False
cycles.diffuse_bounces = 1
cycles.glossy_bounces = 4
#{{ robboeg: 2018-04-18: GLASS GLOSSY BOUNCE
cycles.glassy_bounces = 8
#}} robboeg: 2018-04-18: GLASS GLOSSY BOUNCE
cycles.transmission_bounces = 8
cycles.volume_bounces = 2
#cycles.transparent_min_bounces = 8
cycles.transparent_max_bounces = 8
