"""Generate the furnished apartment for Doggu using Blender in background mode.
World units are metres. The navigation plane uses (x, -y) in Blender coordinates.
"""
import math as m
from pathlib import Path
from random import Random
import sys
import bpy
from mathutils import Matrix, Vector

out = Path(__file__).resolve().parent
rng = Random(42)
rand = rng.uniform
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.world = bpy.data.worlds.new('Daylight')
scene.world.use_nodes = True
scene.world.node_tree.nodes['Background'].inputs[0].default_value = (.61, .73, .92, 1)
scene.world.node_tree.nodes['Background'].inputs[1].default_value = .47
scene.render.film_transparent = True
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
scene.view_settings.exposure = .22
scene.render.image_settings.file_format = 'PNG'
scene.render.image_settings.color_mode = 'RGBA'
scene.render.resolution_percentage = 100
preview = '--preview' in sys.argv
scene.render.resolution_x = 1000 if preview else 2200
scene.render.resolution_y = scene.render.resolution_x * 7 // 10
scene.cycles.samples = 5 if preview else 36
scene.cycles.max_bounces = 5
scene.cycles.use_denoising = True

def rgb(value):
    return tuple((int(value[i:i+2],16)/255)**2.2 for i in (0,2,4)) + (1,)

def mat(name, color, rough=.62, metal=0, grain=None, glow=0):
    a = bpy.data.materials.new(name)
    a.use_nodes = True
    nodes, link = a.node_tree.nodes, a.node_tree.links.new
    bsdf = nodes.get('Principled BSDF')
    for prop,val in [('Base Color',rgb(color)),('Roughness',rough),('Metallic',metal),
                     ('Emission Color',rgb(color)),('Emission Strength',glow)]:
        bsdf.inputs[prop].default_value = val
    if grain:
        coord = nodes.new('ShaderNodeTexCoord')
        scale = nodes.new('ShaderNodeVectorMath')
        scale.operation = 'MULTIPLY'
        scale.inputs[1].default_value = grain[:3]
        link(coord.outputs['Object'],scale.inputs[0])
        noise = nodes.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value = 1
        noise.inputs['Detail'].default_value = 4
        noise.inputs['Distortion'].default_value = .34
        link(scale.outputs[0],noise.inputs['Vector'])
        ramp = nodes.new('ShaderNodeValToRGB')
        for stop,pos,col in zip(ramp.color_ramp.elements,(.27,.75),(color,grain[3])):
            stop.position, stop.color = pos, rgb(col)
        link(noise.outputs[0], ramp.inputs[0])
        link(ramp.outputs[0], bsdf.inputs['Base Color'])
        bump = nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value = .21
        bump.inputs['Distance'].default_value = .009
        link(noise.outputs[0],bump.inputs['Height'])
        link(bump.outputs[0],bsdf.inputs['Normal'])
    return a

def fabric(col,hi):
    return mat('Weave',col,.86,grain=(170,170,170,hi))

oak = [mat('Honey oak',a,.49,grain=(1.8,36,32,b)) for a,b in [
       ('AD7549','E7BE8D'),('B57D55','EDCA96'),('B97F50','E3B181'),('B78159','E1B98A')]]
walnut = mat('Walnut','583620',.45,grain=(1,28,23,'A77142'))
wood = mat('Ash','966642',.48,grain=(2,26,29,'E4B680'))
dark = mat('Graphite','19262B',.36,.26)
trim = mat('Teak','603E30')
steel = mat('Steel','BBC4BE',.25,.84)
brass = mat('Brass','D4A764',.29,.7)
white = mat('Plaster','F7F0DF')
stone = mat('Marble','D3CCC1',.37,grain=(4,6,7,'FFF8F3'))
ceramic = mat('Porcelain','FFFAEA',.25)
sage = mat('Cabinet','53756B',.45)
teal = fabric('265A58','669B8D')
green = [mat('Foliage',c,.45) for c in ['456B34','355D31','658945','87A845','20513C']]
soil = mat('Soil','352218')
terra = mat('Terracotta','CA6641')
rust = fabric('C24B29','F8844F')
lemon = fabric('C98527','FFCB61')
sand = fabric('BFA17A','F6EBD2')
cream = fabric('D4C7AA','FFF8E4')
screen = mat('Screen','1C353A',.16,.25)
led = mat('LED','85FFE1',glow=1.7)
sunny = mat('Sheer','FFEDD0',glow=1.5)
paper = mat('Pages','F4E9DA')

def finish(o,ma,bevel=0,rot=(0,0,0)):
    o.data.materials.append(ma)
    o.rotation_euler = rot
    if bevel:
        mod = o.modifiers.new('Round edges','BEVEL')
        mod.width = bevel
        mod.segments = 5 if bevel>.025 else 3
        mod.harden_normals = True
        o.modifiers.new('Normals','WEIGHTED_NORMAL')
    return o

def box(x,y,z,w,d,h,ma,r=0,rot=(0,0,0)):
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y,z))
    o = bpy.context.object
    o.data.transform(Matrix.Diagonal((w,d,h,1)))
    return finish(o,ma,r,rot)

def tube(x,y,z,r,h,ma,r2=None,bev=.003,rot=(0,0,0)):
    bpy.ops.mesh.primitive_cone_add(vertices=40,radius1=r,radius2=r if r2 is None else r2,
                                    depth=h,location=(x,y,z))
    return finish(bpy.context.object,ma,bev,rot)

def ell(x,y,z,rx,ry,rz,ma,rot=(0,0,0)):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=14,location=(x,y,z))
    o = bpy.context.object
    o.scale = (rx,ry,rz)
    for f in o.data.polygons: f.use_smooth=True
    return finish(o,ma,0,rot)

def stem(a,b,r,ma):
    a,b=Vector(a),Vector(b)
    o=tube(*((a+b)/2),r,(b-a).length,ma,bev=0)
    o.rotation_euler=(b-a).to_track_quat('Z','Y').to_euler()

def plant(x,y,z,s,ma):
    tube(x,y,z+.163*s,.148*s,.324*s,ma,.20*s,.016*s)
    tube(x,y,z+.32*s,.184*s,.013*s,soil)
    for k in range(18):
        a = 2.4*k
        length = s*rand(.25,.39)*(1-k*.025)
        t = z+s*(.36+.037*k)
        px,py = x+length*m.cos(a), y+length*m.sin(a)
        stem((x,y,z+.29*s),(px,py,t),.008*s,green[1])
        ell(px,py,t,.184*s,.085*s,.019*s,rng.choice(green),(rand(-.5,.5),-.16-.047*k,a))

def book(x,y,z,ma,a=0):
    for level,height,col in [(.003,.006,ma),(.021,.03,paper),(.039,.006,ma)]:
        box(x,y,z+level,.235,.303,height,col,.002,(0,0,a))

# Cutaway shell, oak boards, window bays and skirting.
box(0,0,-.115,7.48,5.27,.174,walnut,.037)
for j in range(25):
    x=-3.6
    while x<3.599:
        width=min(rand(1.3,2.2) if x>-3.6 else rand(.25,1.8),3.6-x)
        box(x+width/2,-2.4+j*.2,-.014,max(.001,width-.0025),.198,.028,rng.choice(oak),.0016)
        x+=width
box(0,2.57,.87,7.47,.14,1.81,white,.016)
box(0,2.485,.055,7.2,.03,.11,white,.005)
box(0,-2.565,.01,7.48,.13,.09,white,.013)
box(3.67,0,.04,.14,5.1,.15,white,.012)
box(-3.67,0,.27,.14,5.1,.59,white,.012)
for y in [-2.44,-1.35,-.25,.85,1.95,2.42]:
    box(-3.675,y,1.13,.12,.075,1.28,white,.007)
box(-3.675,0,1.74,.14,5.1,.085,white,.007)
box(-3.675,0,1.12,.09,5.1,.04,white,.004)
box(-3.635,0,.598,.19,5.1,.054,wood,.006)
box(-3.665,2.23,1.15,.13,.52,1.2,white)
box(3.67,1.93,.62,.14,1.15,1.25,white,.013)

# Green galley kitchen, quartz top, hob, sink and open shelves.
box(-2.27,2.2,.44,2.65,.585,.87,trim,.015)
for i in range(5):
    x=-3.33+.53*i
    for z,h in [(.36,.55),(.747,.2)]:
        box(x,1.882,z,.52,.057,h,sage,.012)
        box(x,1.842,z+h*.28,.18,.029,.017,brass,.007)
box(-2.27,2.17,.889,2.69,.691,.065,stone,.015)
box(-2.27,2.49,1.158,2.69,.03,.47,stone,.007)
box(-2.9,2.15,.931,.611,.47,.022,dark,.008)
for x in [-3.065,-2.77]:
    for y in [2.031,2.26]:
        tube(x,y,.945,.10,.009,steel)
        tube(x,y,.954,.093,.012,dark)
tube(-3.065,2.26,1.032,.126,.17,terra,.137,.011)
tube(-3.065,2.26,1.125,.147,.027,terra,bev=.009)
tube(-3.065,2.26,1.16,.036,.052,dark)
for j in [-1,1]: box(-3.065+.16*j,2.26,1.07,.071,.06,.028,dark,.011)
box(-1.8,2.121,.925,.559,.414,.021,steel,.009)
box(-1.8,2.121,.939,.521,.377,.015,dark,.007)
box(-1.8,2.121,.95,.46,.32,.009,steel,.004)
tube(-1.8,2.12,.961,.043,.013,dark)
for a,b in [((0,0,0),(0,0,.28)),((0,0,.28),(0,-.19,.28)),((0,-.19,.28),(0,-.19,.216))]:
    v=Vector((-1.8,2.39,.91))
    stem(v+Vector(a),v+Vector(b),.018,brass)
box(-2.43,2.345,1.411,2.1,.295,.047,wood,.008)
for i in range(5):
    x = -3.25+i*.166
    tube(x,2.33,1.507,.064,.15,ceramic if i%2 else sage)
    tube(x,2.33,1.592,.068,.022,wood)
plant(-1.62,2.32,1.44,.31,terra)
plant(-1.18,2.22,.926,.42,white)
# Oak kitchen island with a fruit bowl and a tea towel.
box(-2.65,.22,.42,1.55,.69,.84,sage,.027)
for j in range(26): box(-3.39+j*.059,-.135,.447,.029,.019,.74,wood,.004)
box(-2.65,.22,.878,1.69,.812,.084,stone,.018)
box(-2.26,.08,.932,.36,.38,.016,teal,.007)
box(-2.26,-.189,.779,.36,.012,.32,teal,.004)
tube(-3.04,.22,.98,.112,.116,wood,.24,.01)
for j in range(7):
    ell(-3.04+.132*m.cos(j*1.9),.22+.113*m.sin(j*1.9),1.061+.021*j,.075,.075,.07,[rust,lemon,green[3]][j%3])


# Lounge, woven rug, cushions and framed geometric prints.
box(1.46,.86,.012,3.53,2.9,.022,cream,.009)
for x in [-.214,3.134]:
    box(x,.86,.025,.022,2.72,.002,teal)
    box(x+.044,.86,.025,.009,2.72,.002,terra)
for y in [-.496,2.216]:
    box(1.46,y,.025,3.37,.022,.002,teal)
for i in range(11):
    y=-.36+i*.21
    box(1.46,y,.024,3.21,.013,.001,sand)
for i in range(46):
    box(-.333,-.546+i*.063,.017,.074,.013,.009,sand)
for x in [.34,2.43]:
    for y in [1.62,2.29]: tube(x,y,.11,.045,.19,walnut)
box(1.39,1.947,.235,2.49,.989,.266,teal,.087)
box(1.39,2.322,.568,2.49,.28,.682,teal,.097)
for i in range(3):
    x=.683+i*.707
    box(x,1.869,.44,.702,.812,.202,teal,.086)
    box(x,2.152,.728,.712,.251,.538,teal,.116,(-.17,0,0))
for i,x in enumerate([.224,2.556]):
    box(x,1.96,.52,.217,1.01,.454,teal,.09)
for x,y,a,col in [(.53,1.85,-.2,lemon),(.91,1.86,.15,cream),(2.195,1.852,-.24,rust)]:
    box(x,y,.742,.451,.212,.454,col,.104,(-.35,a,.14))
    ell(x,y-.104,.757,.022,.018,.022,wood)
for i,x in enumerate([.69,1.41,2.13]):
    box(x,2.452,1.376,.573,.066,.718,walnut,.009)
    box(x,2.413,1.376,.526,.016,.677,paper,.003)
    tube(x,2.39,1.408,.186,.012,[terra,lemon,teal][i],rot=(m.pi/2,0,0))
    box(x,2.373,1.231,.39,.01,.16,[teal,sage,terra][i],.004)
    tube(x+.048,2.358,1.292,.082,.009,paper,rot=(m.pi/2,0,0))
for i in range(5): box(-.783+i*.114,2.448,.876,.055,.104,1.754,wood,.009)
plant(-.448,1.96,0,1.24,terra)
# Table and reading light.
for x in [1.02,1.824]:
    for y in [.207,.586]: stem((x,y,.021),(1.42+(x-1.42)*.84,y,.37),.037,walnut)
box(1.42,.397,.398,1.16,.622,.076,wood,.038)
book(1.133,.381,.437,teal,.08)
book(1.132,.38,.48,terra,-.215)
plant(1.755,.446,.437,.356,ceramic)
tube(1.45,.314,.493,.051,.116,white)
tube(1.45,.314,.553,.042,.004,trim)
tube(3.104,2.084,.035,.239,.061,walnut)
tube(3.104,2.084,.695,.02,1.33,brass)
tube(3.104,2.084,1.34,.299,.36,sunny,.214,.012)
tube(3.104,2.084,1.527,.158,.012,cream)
# Window desk and little upholstered chair.
for x in [-3.404,-2.924]:
    for y in [-2.146,-.879]: box(x,y,.368,.051,.051,.736,walnut,.009)
box(-3.164,-1.52,.753,.649,1.546,.063,wood,.011)
box(-3.25,-1.59,.803,.154,.347,.034,dark,.011)
box(-3.25,-1.59,.951,.042,.091,.315,steel)
box(-3.24,-1.59,1.132,.059,.695,.417,dark,.019,(0,-.121,0))
box(-3.202,-1.59,1.132,.016,.659,.376,screen,.007,(0,-.121,0))
box(-2.994,-1.573,.796,.136,.395,.023,paper,.011)
for i in range(4): box(-3.043+i*.03,-1.573,.811,.003,.36,.003,steel)
book(-3.122,-2.051,.787,rust)
plant(-3.238,-.961,.786,.435,cream)
for x in [-2.696,-2.35]:
    for y in [-1.716,-1.322]: tube(x,y,.224,.024,.45,walnut)
box(-2.519,-1.526,.46,.492,.53,.116,lemon,.055)
box(-2.284,-1.526,.666,.119,.544,.423,lemon,.055,(0,.12,0))
# Pouf, magazines, plant and a low charging mat with three indicator lights.
tube(2.997,.475,.224,.347,.43,rust,bev=.055)
tube(2.997,.475,.431,.359,.129,rust,bev=.045)
book(3,.476,.496,sand,.38)
plant(3.036,-1.928,0,1.19,cream)
box(.70,-1.841,.019,.838,.787,.038,dark,.019)
box(.70,-1.841,.041,.76,.714,.012,sage,.006)
tube(.70,-1.841,.05,.304,.012,led)
tube(.70,-1.841,.058,.279,.006,dark)
box(.70,-2.307,.119,.677,.143,.238,dark,.047)
for x in [.623,.70,.777]: box(x,-2.309,.241,.041,.027,.012,led,.006)

def light(kind,pos,aim,energy,size,color):
    bpy.ops.object.light_add(type=kind,location=pos)
    o=bpy.context.object
    o.rotation_euler=(Vector(aim)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
    o.data.energy=energy
    o.data.color=color
    if kind=='SUN':
        o.data.angle=size
    else:
        o.data.shape='DISK'
        o.data.size=size

light('SUN',(-7.9,2.4,3.9),(0,0,0),4.15,.048,(1,.842,.654))
light('AREA',(-4.1,-.64,3.63),(.55,0,0),250,3.35,(1,.884,.765))
light('AREA',(2.3,-2.5,5.7),(0,0,0),318,4,(.87,.94,1))
# The browser and the render share an orthographic projection.
s=.72
c=m.sqrt(1-s*s)
eye=Vector((c*m.sin(.10),-c*m.cos(.10),s))
bpy.ops.object.camera_add(location=Vector((0,0,.8))+eye*15)
cam=bpy.context.object
cam.rotation_euler=(-eye).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
cam.data.ortho_scale=8.45
scene.camera=cam
scene.render.filepath=str(out / ('preview.png' if preview else 'room.png'))
bpy.ops.render.render(write_still=True)


# Save the visible surface height in cm for depth testing the live robot.
# This uses the same orthographic rays as the colour pass, including bevels.
def height_pass():
    from mathutils.bvhtree import BVHTree
    from struct import pack
    from zlib import compress, crc32
    vertices, triangles = [], []
    depsgraph = bpy.context.evaluated_depsgraph_get()
    for obj in depsgraph.objects:
        if obj.type != 'MESH': continue
        base = len(vertices)
        matrix = obj.matrix_world
        vertices.extend(matrix @ v.co for v in obj.data.vertices)
        triangles.extend(tuple(i + base for i in tri.vertices) for tri in obj.data.loop_triangles)
    tree = BVHTree.FromPolygons(vertices,triangles,all_triangles=True)
    w,h = 1200,840
    basis = cam.matrix_world.to_3x3()
    dx = (basis @ Vector((1,0,0))) * (cam.data.ortho_scale/w)
    dy = (basis @ Vector((0,-1,0))) * (cam.data.ortho_scale/w)
    origin = cam.location - dx*((w-1)/2) - dy*((h-1)/2)
    def chunk(kind, data):
        return pack('>I',len(data)) + kind + data + pack('>I',crc32(kind+data))
    rows = bytearray()
    for j in range(h):
        start = origin + dy*j
        rows.append(0)
        for i in range(w):
            hit = tree.ray_cast(start+dx*i,-eye,30)[0]
            rows.append(min(255,max(0,round(hit.z*100))) if hit else 0)
    (out/'height.png').write_bytes(b'\x89PNG\r\n\x1a\n'+
        chunk(b'IHDR',pack('>IIBBBBB',w,h,8,0,0,0,0))+
        chunk(b'IDAT',compress(rows,9))+chunk(b'IEND',b''))

if not preview: height_pass()
