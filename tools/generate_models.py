"""Create the game's original rigged low-poly character models in Blender."""

import bpy
import math
import os
import subprocess
import sys
from mathutils import Vector


def args():
    values = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    output = values[0] if values else os.path.abspath("assets/models")
    selected = values[1] if len(values) > 1 else None
    return output, selected


OUT, SELECTED_MODEL = args()
os.makedirs(OUT, exist_ok=True)


def clear_scene():
    for obj in bpy.data.objects:
        obj.animation_data_clear()
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for data in list(bpy.data.actions):
        bpy.data.actions.remove(data, do_unlink=True)


def material(name, color, roughness=0.62):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1.0)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*color, 1.0)
    bsdf.inputs["Roughness"].default_value = roughness
    return mat


M = {
    "fur": material("warm caramel fur", (0.68, 0.39, 0.20)),
    "cream": material("cream fur", (0.96, 0.86, 0.67)),
    "dark": material("deep brown", (0.12, 0.08, 0.07), 0.35),
    "white": material("warm white", (0.98, 0.96, 0.91), 0.32),
    "black": material("near black", (0.025, 0.03, 0.04), 0.28),
    "pink": material("soft pink", (0.95, 0.30, 0.38)),
    "orange": material("bright orange", (0.94, 0.30, 0.09)),
    "flame": material("golden flame", (1.0, 0.70, 0.12), 0.3),
    "yellow": material("sunny yellow", (1.0, 0.72, 0.08)),
    "blue": material("ocean blue", (0.17, 0.61, 0.78)),
    "blue_light": material("light blue", (0.41, 0.80, 0.91)),
    "shell": material("shell brown", (0.43, 0.22, 0.11)),
    "shell_light": material("shell gold", (0.76, 0.49, 0.23)),
    "green": material("leaf green", (0.20, 0.56, 0.24)),
    "green_light": material("fresh green", (0.39, 0.78, 0.28)),
    "teal": material("mint body", (0.22, 0.69, 0.61)),
    "red": material("ruby red", (0.81, 0.12, 0.16)),
    "purple": material("violet fur", (0.49, 0.27, 0.64)),
    "lavender": material("lavender", (0.73, 0.49, 0.82)),
    "shirt": material("trainer jacket", (0.09, 0.33, 0.71)),
    "shirt_light": material("jacket trim", (0.30, 0.63, 0.94)),
    "skin": material("warm skin", (0.88, 0.55, 0.36)),
    "pants": material("dark trousers", (0.13, 0.17, 0.28)),
    "bag": material("adventure pack", (0.75, 0.24, 0.12)),
}

BONES = {
    "Root": ((0, 0, 0.02), (0, 0, 0.42), None),
    "Body": ((0, 0, 0.40), (0, 0, 0.98), "Root"),
    "Head": ((0, 0, 0.92), (0, 0, 1.46), "Body"),
    "Arm.L": ((-0.31, 0, 0.86), (-0.52, 0, 0.48), "Body"),
    "Arm.R": ((0.31, 0, 0.86), (0.52, 0, 0.48), "Body"),
    "Leg.L": ((-0.20, 0, 0.34), (-0.26, 0, 0.04), "Root"),
    "Leg.R": ((0.20, 0, 0.34), (0.26, 0, 0.04), "Root"),
    "Tail": ((0, 0.25, 0.58), (0, 0.72, 0.82), "Body"),
    "Ear.L": ((-0.18, 0, 1.30), (-0.27, 0, 1.62), "Head"),
    "Ear.R": ((0.18, 0, 1.30), (0.27, 0, 1.62), "Head"),
}


def make_rig(name):
    data = bpy.data.armatures.new(name + " rig")
    rig = bpy.data.objects.new(name + " rig", data)
    bpy.context.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    for bone_name, (head, tail, parent_name) in BONES.items():
        bone = data.edit_bones.new(bone_name)
        bone.head = head
        bone.tail = tail
    for bone_name, (_, _, parent_name) in BONES.items():
        if parent_name:
            data.edit_bones[bone_name].parent = data.edit_bones[parent_name]
    bpy.ops.object.mode_set(mode="OBJECT")
    rig.select_set(False)
    return rig


def keep_part(obj, mat, bone):
    obj.name = "part_" + str(len(Parts))
    obj.data.materials.append(mat)
    obj["bone_name"] = bone
    Parts.append(obj)
    return obj


def sphere(name, loc, scale, mat, bone="Body", segments=20, rings=12):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=segments, ring_count=rings, radius=1,
                                         location=loc)
    obj = bpy.context.object
    obj.name = name
    obj.scale = scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    for face in obj.data.polygons:
        face.use_smooth = True
    return keep_part(obj, mat, bone)


def cone(name, loc, radius, depth, mat, bone, tilt=0.0):
    bpy.ops.mesh.primitive_cone_add(vertices=12, radius1=radius, radius2=0.012,
                                    depth=depth, location=loc,
                                    rotation=(tilt, 0, 0))
    obj = bpy.context.object
    for face in obj.data.polygons:
        face.use_smooth = True
    return keep_part(obj, mat, bone)


def cube(name, loc, scale, mat, bone="Body", bevel=0.08):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    obj = bpy.context.object
    obj.name = name
    obj.scale = scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if bevel:
        mod = obj.modifiers.new("soft edges", "BEVEL")
        mod.width = bevel
        mod.segments = 2
        bpy.context.view_layer.objects.active = obj
        bpy.ops.object.modifier_apply(modifier=mod.name)
    for face in obj.data.polygons:
        face.use_smooth = True
    return keep_part(obj, mat, bone)


def rod(name, start, end, radius, mat, bone, radius2=None):
    a = Vector(start)
    b = Vector(end)
    delta = b - a
    bpy.ops.mesh.primitive_cone_add(vertices=12, radius1=radius,
                                    radius2=radius if radius2 is None else radius2,
                                    depth=delta.length, location=(a + b) / 2)
    obj = bpy.context.object
    obj.rotation_mode = "QUATERNION"
    obj.rotation_quaternion = delta.to_track_quat("Z", "Y")
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=False)
    for face in obj.data.polygons:
        face.use_smooth = True
    return keep_part(obj, mat, bone)


def torus(loc, major, minor, mat, bone):
    bpy.ops.mesh.primitive_torus_add(major_radius=major, minor_radius=minor,
                                     major_segments=20, minor_segments=8, location=loc)
    return keep_part(bpy.context.object, mat, bone)


def eyes(z=1.27, x=0.14, size=0.075, iris=None, face_y=-0.46):
    for side in (-1, 1):
        sphere("eye white", (side*x, face_y, z), (size*1.12, size*0.72, size*1.20), M["white"], "Head")
        sphere("eye pupil", (side*x, face_y-0.055, z+0.003), (size*0.58, size*0.27, size*0.72),
               M["black"] if iris is None else iris, "Head", 16, 10)
        sphere("eye glint", (side*x-0.015, face_y-0.078, z+0.035), (size*0.22, size*0.08, size*0.23),
               M["white"], "Head", 12, 8)


def smile(z=1.12):
    sphere("nose", (0, -0.49, z+0.025), (0.055, 0.025, 0.04), M["dark"], "Head", 14, 8)
    sphere("mouth", (0, -0.485, z-0.045), (0.09, 0.025, 0.035), M["dark"], "Head", 16, 8)


def paws(body_mat, z=0.16):
    for x in (-0.32, 0.32):
        for y in (-0.19, 0.22):
            sphere("paw", (x, y, z), (0.19, 0.21, 0.17), body_mat,
                   "Leg.L" if x < 0 else "Leg.R")


def build_eevee():
    sphere("rounded body", (0, 0.04, 0.68), (0.49, 0.38, 0.44), M["fur"])
    sphere("head", (0, -0.10, 1.18), (0.38, 0.34, 0.37), M["fur"], "Head")
    sphere("fluffy collar", (0, -0.11, 0.92), (0.46, 0.34, 0.24), M["cream"], "Body")
    for x in (-0.16, 0.16):
        cone("long ear", (x*1.55, -0.04, 1.58), 0.17, 0.62, M["fur"],
             "Ear.L" if x < 0 else "Ear.R", tilt=x*0.8)
        sphere("pink inner ear", (x*1.55, -0.145, 1.57), (0.075, 0.035, 0.22), M["pink"],
               "Ear.L" if x < 0 else "Ear.R")
    eyes(1.24, 0.17, 0.07, M["dark"])
    smile(1.10)
    paws(M["fur"])
    sphere("tail base", (0.12, 0.40, 0.77), (0.27, 0.33, 0.26), M["fur"], "Tail")
    sphere("bushy tail", (0.23, 0.68, 0.94), (0.31, 0.34, 0.32), M["fur"], "Tail")
    sphere("white tail tip", (0.25, 0.89, 1.04), (0.22, 0.20, 0.24), M["cream"], "Tail")


def build_charmander():
    sphere("orange body", (0, 0.05, 0.68), (0.42, 0.36, 0.48), M["orange"])
    sphere("head", (0, -0.13, 1.24), (0.39, 0.34, 0.34), M["orange"], "Head")
    sphere("yellow belly", (0, -0.385, 0.66), (0.29, 0.10, 0.38), M["flame"])
    for side in (-1, 1):
        sphere("arm", (side*0.43, -0.02, 0.74), (0.15, 0.19, 0.30), M["orange"],
               "Arm.L" if side < 0 else "Arm.R")
        sphere("foot", (side*0.27, -0.12, 0.14), (0.20, 0.28, 0.14), M["orange"],
               "Leg.L" if side < 0 else "Leg.R")
    eyes(1.29, 0.16, 0.09, M["blue"])
    smile(1.14)
    rod("tail", (0.0, 0.30, 0.47), (0.03, 0.65, 0.70), 0.14, M["orange"], "Tail", 0.085)
    sphere("tail flame", (0.03, 0.72, 0.84), (0.16, 0.18, 0.23), M["orange"], "Tail")
    cone("gold flame tip", (0.03, 0.73, 1.02), 0.14, 0.42, M["flame"], "Tail")


def build_squirtle():
    sphere("blue body", (0, 0.02, 0.63), (0.46, 0.39, 0.43), M["blue"])
    sphere("large head", (0, -0.12, 1.19), (0.40, 0.35, 0.35), M["blue"] ,"Head")
    eyes(1.24, 0.16, 0.085, M["dark"])
    smile(1.10)
    for side in (-1, 1):
        sphere("arm", (side*0.48, -0.02, 0.70), (0.18, 0.20, 0.25), M["blue"],
               "Arm.L" if side < 0 else "Arm.R")
        sphere("foot", (side*0.27, -0.13, 0.14), (0.21, 0.25, 0.14), M["blue"],
               "Leg.L" if side < 0 else "Leg.R")
    sphere("shell", (0, 0.26, 0.69), (0.48, 0.28, 0.47), M["shell"])
    sphere("shell inner", (0, 0.035, 0.68), (0.34, 0.07, 0.35), M["shell_light"])
    torus((0, 0.01, 0.68), 0.31, 0.025, M["shell"], "Body")
    for side in (-1, 1):
        rod("shell seam", (0, 0.02, 0.68), (side*0.31, 0.03, 0.68), 0.018, M["shell"], "Body")
    rod("curled tail", (0.0, 0.28, 0.45), (0.12, 0.56, 0.63), 0.12, M["blue"], "Tail", 0.07)


def build_bulbasaur():
    sphere("teal body", (0, 0.04, 0.52), (0.55, 0.48, 0.44), M["teal"])
    sphere("head", (0, -0.31, 0.86), (0.43, 0.35, 0.33), M["teal"], "Head")
    eyes(0.90, 0.19, 0.08, M["red"], -0.64)
    smile(0.75)
    for x, y, z in [(-0.4, -0.12, .48),(.4,-.12,.48),(-.37,.28,.52),(.37,.28,.52)]:
        sphere("sturdy leg", (x,y,z), (.20,.24,.25), M["teal"], "Leg.L" if x < 0 else "Leg.R")
        for claw in (-1,1):
            cone("tiny claw", (x+claw*.07,y-.18,z-.05), .035,.10,M["cream"],
                 "Leg.L" if x < 0 else "Leg.R", tilt=.25)
    sphere("plant bulb", (0, 0.40, 1.06), (0.43, 0.42, 0.39), M["green"], "Tail")
    for side in (-1,1):
        leaf = sphere("large leaf", (side*.35, 0.30, 1.32), (.18,.11,.44),
                      M["green_light"], "Tail")
        leaf.rotation_euler[1] = side * math.radians(35)
        rod("leaf vein", (0, .18, 1.10), (side*.34,.18,1.52), .018, M["flame"], "Tail")
    for x,y,z in [(-.30,-.18,.71),(.30,-.18,.70),(-.38,.05,.80),(.36,.06,.81)]:
        sphere("dark green spots", (x,y,z), (.09,.035,.075), M["green"], "Body", 12, 8)


def build_pikachu():
    sphere("yellow body", (0, 0.03, 0.66), (.39,.34,.45), M["yellow"])
    sphere("round head", (0,-.10,1.22), (.39,.34,.36), M["yellow"], "Head")
    for side in (-1,1):
        cone("long ear", (side*.25,-.01,1.62), .14,.65,M["yellow"],
             "Ear.L" if side < 0 else "Ear.R", tilt=side*.28)
        sphere("black ear tip", (side*.25,-.01,1.90), (.11,.12,.15),M["black"],
               "Ear.L" if side < 0 else "Ear.R")
        sphere("cheek", (side*.29,-.39,1.10), (.12,.05,.11), M["red"], "Head")
        sphere("arm", (side*.40,-.02,.66), (.14,.18,.25), M["yellow"],
               "Arm.L" if side < 0 else "Arm.R")
        sphere("foot", (side*.25,-.1,.14), (.20,.22,.14), M["yellow"],
               "Leg.L" if side < 0 else "Leg.R")
    eyes(1.27,.15,.075,M["black"])
    smile(1.10)
    cube("tail lower", (0,.43,.70), (.17,.22,.50), M["yellow"], "Tail")
    cube("tail zigzag", (.23,.52,.92), (.50,.20,.18), M["yellow"], "Tail")
    cube("tail top", (.43,.52,1.16), (.18,.20,.45), M["yellow"], "Tail")
    cube("tail tip", (.58,.52,1.36), (.30,.20,.18), M["yellow"], "Tail")


def build_rattata():
    sphere("violet body", (0,.04,.57), (.48,.39,.39), M["purple"])
    sphere("rat head", (0,-.22,.99), (.38,.33,.32), M["purple"], "Head")
    for side in (-1,1):
        sphere("large ear", (side*.26,-.10,1.29), (.18,.14,.21),M["purple"],
               "Ear.L" if side < 0 else "Ear.R")
        sphere("pink ear", (side*.26,-.22,1.30), (.10,.05,.12),M["pink"],
               "Ear.L" if side < 0 else "Ear.R")
        sphere("arm", (side*.38,-.10,.61), (.14,.17,.22), M["purple"],
               "Arm.L" if side < 0 else "Arm.R")
        sphere("paw", (side*.27,-.13,.14), (.18,.23,.13), M["lavender"],
               "Leg.L" if side < 0 else "Leg.R")
        rod("whisker", (side*.10,-.49,.89), (side*.50,-.43,.93), .012, M["white"], "Head", .004)
    eyes(1.02,.15,.075,M["red"],-.53)
    smile(.90)
    cone("front tooth L", (-.045,-.49,.83), .033,.13,M["white"],"Head",tilt=.1)
    cone("front tooth R", (.045,-.49,.83), .033,.13,M["white"],"Head",tilt=-.1)
    rod("tail", (0,.30,.48),(.15,.55,.72),.07,M["pink"],"Tail",.04)
    rod("tail tip", (.15,.55,.72),(-.05,.72,.90),.045,M["pink"],"Tail",.025)


def build_trainer():
    sphere("jacket", (0,0,.82), (.34,.24,.48), M["shirt"], "Body")
    sphere("shirt collar", (0,-.22,1.08), (.21,.035,.09), M["shirt_light"], "Body")
    sphere("face", (0,-.035,1.43), (.25,.23,.29), M["skin"], "Head")
    sphere("hair", (0,.02,1.62), (.27,.24,.19), M["dark"], "Head")
    sphere("cap", (0,-.03,1.78), (.31,.28,.10), M["red"], "Head")
    cube("cap brim", (0,-.25,1.72), (.37,.18,.05), M["red"], "Head", .025)
    eyes(1.46,.11,.06,M["dark"],-.27)
    smile(1.34)
    for side in (-1,1):
        sphere("sleeve", (side*.34,-.01,.92), (.15,.18,.21), M["shirt_light"],
               "Arm.L" if side < 0 else "Arm.R")
        rod("arm", (side*.36,0,.85), (side*.43,-.09,.51), .10, M["skin"],
            "Arm.L" if side < 0 else "Arm.R", .075)
        sphere("hand", (side*.43,-.09,.48), (.10,.09,.10), M["skin"],
               "Arm.L" if side < 0 else "Arm.R")
        sphere("pants", (side*.15,.02,.32), (.17,.20,.33), M["pants"],
               "Leg.L" if side < 0 else "Leg.R")
        sphere("boot", (side*.17,-.09,.08), (.20,.29,.12), M["dark"],
               "Leg.L" if side < 0 else "Leg.R")
    cube("backpack", (-.31,.20,.87), (.23,.20,.37), M["bag"], "Body", .07)
    sphere("pack clasp", (-.31,.085,.84), (.05,.03,.07), M["flame"], "Body")


BUILDERS = {
    "eevee": build_eevee,
    "charmander": build_charmander,
    "squirtle": build_squirtle,
    "bulbasaur": build_bulbasaur,
    "pikachu": build_pikachu,
    "rattata": build_rattata,
    "trainer": build_trainer,
}


def make_animations(rig):
    scene = bpy.context.scene
    scene.render.fps = 24
    tracks = {
        "idle": [1, 13, 25, 37, 49],
        "walk": [1, 7, 13, 19, 25],
        "attack": [1, 6, 12, 18, 24],
    }
    created = {}
    for action_name, frames in tracks.items():
        action = bpy.data.actions.new(rig.name + " " + action_name)
        created[action_name] = action
        rig.animation_data_create()
        rig.animation_data.action = action
        for bone_name in BONES:
            pose = rig.pose.bones[bone_name]
            pose.rotation_mode = "XYZ"
            for step, frame in enumerate(frames):
                t = step / (len(frames) - 1)
                pose.rotation_euler = (0,0,0)
                pose.location = (0,0,0)
                if action_name == "idle":
                    wave = math.sin(t * math.tau)
                    if bone_name == "Root": pose.location.z = 0.035 * (1 - math.cos(t*math.tau))
                    if bone_name == "Head": pose.rotation_euler[1] = 0.035 * wave
                    if bone_name == "Tail": pose.rotation_euler[0] = 0.16 * wave
                    if bone_name.startswith("Ear."): pose.rotation_euler[1] = 0.05 * wave
                elif action_name == "walk":
                    wave = math.sin(t * math.tau)
                    if bone_name == "Root": pose.location.z = 0.08 * abs(wave)
                    if bone_name == "Leg.L": pose.rotation_euler[0] = 0.42 * wave
                    if bone_name == "Leg.R": pose.rotation_euler[0] = -0.42 * wave
                    if bone_name == "Arm.L": pose.rotation_euler[0] = -0.22 * wave
                    if bone_name == "Arm.R": pose.rotation_euler[0] = 0.22 * wave
                    if bone_name == "Tail": pose.rotation_euler[0] = 0.24 * wave
                else:
                    pulse = [0.0, -0.15, 0.28, -0.05, 0.0][step]
                    if bone_name == "Root": pose.location.z = pulse
                    if bone_name == "Body": pose.rotation_euler[0] = [0,0.12,-0.5,-0.25,0][step]
                    if bone_name == "Arm.L": pose.rotation_euler[0] = [0,-.2,-.8,-.4,0][step]
                    if bone_name == "Arm.R": pose.rotation_euler[0] = [0,-.2,-.8,-.4,0][step]
                    if bone_name == "Tail": pose.rotation_euler[0] = [0,.15,-.25,.1,0][step]
                pose.keyframe_insert(data_path="location", frame=frame, group=bone_name)
                pose.keyframe_insert(data_path="rotation_euler", frame=frame, group=bone_name)
        action.frame_range = (frames[0], frames[-1])
    rig.animation_data.action = None
    for action_name in tracks:
        action = created[action_name]
        track = rig.animation_data.nla_tracks.new()
        track.name = action_name
        strip = track.strips.new(action_name, 1, action)
        strip.action_frame_start = action.frame_range[0]
        strip.action_frame_end = action.frame_range[1]
        strip.frame_start = 1
        strip.blend_type = "REPLACE"
    return created


def export_model(name, builder):
    global Parts
    clear_scene()
    Parts = []
    rig = make_rig(name)
    builder()

    # Give each anatomical mesh part a full-weight bone group before joining.
    for obj in Parts:
        bone_name = obj["bone_name"]
        group = obj.vertex_groups.new(name=bone_name)
        group.add(list(range(len(obj.data.vertices))), 1.0, "REPLACE")

    bpy.ops.object.select_all(action="DESELECT")
    for obj in Parts: obj.select_set(True)
    bpy.context.view_layer.objects.active = Parts[0]
    bpy.ops.object.join()
    model = bpy.context.object
    model.name = name + " mesh"
    modifier = model.modifiers.new("character skeleton", "ARMATURE")
    modifier.object = rig
    model.parent = rig
    model.matrix_parent_inverse = rig.matrix_world.inverted()
    rig.select_set(True)
    model.select_set(True)
    bpy.context.view_layer.objects.active = rig
    make_animations(rig)
    bpy.context.scene.frame_start = 1
    bpy.context.scene.frame_end = 49
    bpy.ops.export_scene.gltf(
        filepath=os.path.join(OUT, name + ".glb"),
        export_format="GLB",
        export_animations=True,
        export_nla_strips=True,
        export_skins=True,
        export_apply=True,
        export_yup=True,
    )
    print("Created", os.path.join(OUT, name + ".glb"))


if SELECTED_MODEL:
    export_model(SELECTED_MODEL, BUILDERS[SELECTED_MODEL])
else:
    for model_name in BUILDERS:
        subprocess.run([
            bpy.app.binary_path,
            "--background",
            "--python",
            os.path.abspath(__file__),
            "--",
            OUT,
            model_name,
        ], check=True)
