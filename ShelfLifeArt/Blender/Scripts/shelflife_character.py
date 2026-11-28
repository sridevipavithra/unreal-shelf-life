"""
Shelf Life character builder (Pip, Tock). Builds on shelflife_kit (same palette,
materials and style as the props). Docs/02 + Docs/09 §6-7.

  * Toy skeleton that reuses UEFN-mannequin bone NAMES for matching bones
    (root, pelvis, spine_01.., thigh_l..) so Unreal's IK Retargeter can map
    chains automatically. It is a NEW skeleton (proportions differ too much to
    share SK_UEFN_Mannequin) — see ShelfLifeArt/Blender/Characters/README.md.
  * Hard toy parts, each weighted 100% to one bone (no smooth weights).
  * Built in metres, then converted to a centimetre scene (unit scale 0.01) so
    the FBX has unit factor 1 and no object scale (Interchange ignores object
    scale — the same issue the props hit).
  * Front = Blender -Y. Exported without axis conversion, so in Unreal the mesh
    faces +Y like the UE mannequins (Character BPs rotate the mesh -90 yaw).
  * Animations: in place, 30 fps, start frame 1, one action per clip; all clips
    exported in the character's FBX (one Unreal AnimSequence each).
"""

import math

import bmesh
import bpy
from mathutils import Matrix, Quaternion, Vector

from shelflife_kit import Asset, make_materials  # noqa: F401  (Asset reused for scene setup)

CM = 100.0
FPS = 30


def align_z_to(direction):
    """Rotation matrix taking local +Z to `direction` (for rods/rings along a bone)."""
    return Vector((0, 0, 1)).rotation_difference(Vector(direction).normalized()).to_matrix().to_4x4()


def _seg_dist(p, a, b):
    ab = b - a
    t = max(0.0, min(1.0, (p - a).dot(ab) / max(ab.length_squared, 1e-9)))
    return (p - (a + ab * t)).length


class Character(Asset):
    """
    ch = Character("SK_Pip", "Characters/Pip", root)
    ch.bone("pelvis", head, tail, parent="root") ...
    bm = new_bm(); add_...(bm, ...); ch.part("pelvis", bm, "walnut")
    ch.build()                      # armature + skinned mesh, converted to cm
    ch.action("A_Pip_Idle", 61, {1: {...}, 31: {...}, 61: {...}})
    ch.finish(height=0.75)
    """

    def __init__(self, name, folder, root):
        super().__init__(name, folder, root)
        self.scene.render.fps = FPS
        self.bones = []      # (name, head, tail, parent)
        self.parts = []      # (bone, bmesh, material key)
        self.sockets = {}    # name -> (bone, point in metres, Blender space)
        self.arm_obj = None
        self.mesh_obj = None

    # ---- definition -------------------------------------------------------
    def bone(self, name, head, tail, parent=None):
        self.bones.append((name, Vector(head), Vector(tail), parent))

    def mirror_bones(self, names):
        """Add _r copies of the given _l bones (mirrored in X)."""
        defs = {b[0]: b for b in self.bones}
        for n in names:
            _, h, t, p = defs[n]
            m = lambda v: Vector((-v.x, v.y, v.z))  # noqa: E731
            self.bone(n[:-2] + "_r", m(h), m(t), p[:-2] + "_r" if p and p.endswith("_l") else p)

    def part(self, bone, bm, mat_key):  # overrides Asset.part: collect, skin later
        self.parts.append((bone, bm, mat_key))

    def socket(self, name, bone, point):
        self.sockets[name] = (bone, Vector(point))

    def bone_dir(self, name):
        for n, h, t, _ in self.bones:
            if n == name:
                return h, t
        raise KeyError(name)

    # ---- build ------------------------------------------------------------
    def build(self):
        # Armature: object named "Armature" so Unreal uses bone "root" as the root
        # (no extra bone named after the object).
        arm = bpy.data.armatures.new(f"{self.name}_Rig")
        self.arm_obj = bpy.data.objects.new("Armature", arm)
        self.exp_col.objects.link(self.arm_obj)
        bpy.context.view_layer.objects.active = self.arm_obj
        bpy.ops.object.mode_set(mode="EDIT")
        for name, head, tail, parent in self.bones:
            eb = arm.edit_bones.new(name)
            eb.head, eb.tail = head * CM, tail * CM
            if parent:
                eb.parent = arm.edit_bones[parent]
            eb.use_deform = True
        bpy.ops.object.mode_set(mode="OBJECT")

        # One skinned mesh; every part 100% weighted to its bone.
        bone_names = [b[0] for b in self.bones]
        mats, slot = [], {}
        combined = bmesh.new()
        dl = combined.verts.layers.deform.verify()
        for bone, bm, key in self.parts:
            bmesh.ops.scale(bm, vec=(CM, CM, CM), verts=bm.verts)
            if key not in slot:
                slot[key] = len(mats)
                mats.append(self.mat[key])
            tmp = bpy.data.meshes.new("tmp")
            bm.to_mesh(tmp)
            bm.free()
            before_v, before_f = set(combined.verts), set(combined.faces)
            combined.from_mesh(tmp)
            bpy.data.meshes.remove(tmp)
            new_verts = [v for v in combined.verts if v not in before_v]
            if isinstance(bone, (tuple, list)):
                # One continuous part shared by a chain of bones (seamless limbs): each vertex follows its
                # nearest bone segment, blended across the joint so bends stay smooth.
                segs = [(bone_names.index(b), *[x * CM for x in self.bone_dir(b)]) for b in bone]
                blend = 0.02 * CM
                for v in new_verts:
                    ds = sorted(((_seg_dist(v.co, h, t), gi) for gi, h, t in segs))
                    (d1, g1), (d2, g2) = ds[0], ds[1] if len(ds) > 1 else (ds[0][0] + 1e9, ds[0][1])
                    if d2 - d1 < blend:
                        w1 = 0.5 + 0.5 * (d2 - d1) / blend
                        v[dl][g1], v[dl][g2] = w1, 1.0 - w1
                    else:
                        v[dl][g1] = 1.0
            else:
                gi = bone_names.index(bone)
                for v in new_verts:
                    v[dl][gi] = 1.0
            for f in combined.faces:
                if f not in before_f:
                    f.material_index = slot[key]
        ngons = [f for f in combined.faces if len(f.verts) > 4]
        if ngons:
            bmesh.ops.triangulate(combined, faces=ngons)
        bmesh.ops.recalc_face_normals(combined, faces=combined.faces)
        mesh = bpy.data.meshes.new(self.name)
        combined.to_mesh(mesh)
        combined.free()
        for m in mats:
            mesh.materials.append(m)
        mesh.shade_smooth()
        mesh.set_sharp_from_angle(angle=math.radians(getattr(self, "sharp_angle", 35)))
        self.mesh_obj = bpy.data.objects.new(self.name, mesh)
        self.exp_col.objects.link(self.mesh_obj)
        for n in bone_names:
            self.mesh_obj.vertex_groups.new(name=n)
        self.mesh_obj.parent = self.arm_obj
        self.mesh_obj.modifiers.new("Armature", "ARMATURE").object = self.arm_obj

        # Centimetre scene: 1 Blender unit = 1 cm, still displayed in metres.
        self.scene.unit_settings.scale_length = 0.01
        for pb in self.arm_obj.pose.bones:
            pb.rotation_mode = "QUATERNION"

    # ---- animation --------------------------------------------------------
    def _rest_rot(self, bone):
        return self.arm_obj.data.bones[bone].matrix_local.to_3x3()

    def _quat(self, bone, rots):
        """rots = [(axis 'X'|'Y'|'Z', degrees), ...] about armature (world) axes,
        applied in order. Front is -Y, so for a limb hanging down: X- swings it
        forward, X+ backward (knees bend with calf X+, elbows forward with X-).
        Y rolls sideways, Z turns left/right."""
        rest_inv = self._rest_rot(bone).inverted()
        q = Quaternion()
        for axis, deg in rots:
            world_axis = {"X": Vector((1, 0, 0)), "Y": Vector((0, 1, 0)), "Z": Vector((0, 0, 1))}[axis]
            q = Quaternion(rest_inv @ world_axis, math.radians(deg)) @ q
        return q

    def action(self, name, end_frame, keys, loop=True):
        """keys = {frame: {bone: [(axis, deg), ...], "loc:<bone>": (x, y, z) metres}}.
        Every bone named anywhere in the clip is keyed at every key frame (unnamed
        at a frame -> rest), so poses never leak between clips."""
        ad = self.arm_obj.animation_data or self.arm_obj.animation_data_create()
        act = bpy.data.actions.new(name)
        act.use_fake_user = True
        ad.action = act
        rot_bones = sorted({b for k in keys.values() for b in k if ":" not in b})
        loc_bones = sorted({b[4:] for k in keys.values() for b in k if b.startswith("loc:")})
        scale_bones = sorted({b[6:] for k in keys.values() for b in k if b.startswith("scale:")})
        for frame, pose in sorted(keys.items()):
            for b in rot_bones:
                pb = self.arm_obj.pose.bones[b]
                pb.rotation_quaternion = self._quat(b, pose.get(b, []))
                pb.keyframe_insert("rotation_quaternion", frame=frame, group=b)
            for b in loc_bones:
                pb = self.arm_obj.pose.bones[b]
                world = Vector(pose.get("loc:" + b, (0, 0, 0))) * CM
                pb.location = self._rest_rot(b).inverted() @ world
                pb.keyframe_insert("location", frame=frame, group=b)
            for b in scale_bones:   # "scale:<bone>": (x, y, z) in BONE space (Y runs along the bone)
                pb = self.arm_obj.pose.bones[b]
                pb.scale = Vector(pose.get("scale:" + b, (1, 1, 1)))
                pb.keyframe_insert("scale", frame=frame, group=b)
        act.frame_range = (1, end_frame)
        act.use_frame_range = True
        act.use_cyclic = loop
        # reset pose so the next clip starts clean
        for pb in self.arm_obj.pose.bones:
            pb.rotation_quaternion = Quaternion()
            pb.location = Vector()
            pb.scale = Vector((1, 1, 1))
        return act

    # ---- finish -----------------------------------------------------------
    def finish(self, height=None, tol=0.03):
        tag = f"[{self.name}]"
        pts = [self.mesh_obj.matrix_world @ v.co for v in self.mesh_obj.data.vertices]
        mn = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts))) / CM
        mx = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts))) / CM
        d = mx - mn
        ok = abs(mn.z) < 0.002
        print(f"{tag} bones {len(self.bones)}  tris {sum(len(p.vertices) - 2 for p in self.mesh_obj.data.polygons)}"
              f"  size W x D x H = {d.x:.3f} x {d.y:.3f} x {d.z:.3f} m  min Z {mn.z:.4f}")
        if height is not None:
            good = abs(d.z - height) <= tol
            ok &= good
            print(f"{tag} height {d.z:.3f} vs target {height:.3f} {'ok' if good else 'OUT OF RANGE'}")
        print(f"{tag} actions: {[a.name for a in bpy.data.actions]}")
        print(f"{tag} bounds check: {'PASS' if ok else 'FAIL'}")

        # Rest pose in the saved file, no active action.
        self.arm_obj.animation_data.action = None
        self.blend_path.parent.mkdir(parents=True, exist_ok=True)
        self.fbx_path.parent.mkdir(parents=True, exist_ok=True)
        bpy.ops.wm.save_as_mainfile(filepath=str(self.blend_path))
        for o in bpy.context.view_layer.objects:
            o.select_set(o in (self.arm_obj, self.mesh_obj))
        bpy.context.view_layer.objects.active = self.arm_obj
        bpy.ops.export_scene.fbx(
            filepath=str(self.fbx_path),
            use_selection=True,
            object_types={"ARMATURE", "MESH"},
            axis_forward="Y", axis_up="Z",          # no conversion: faces +Y in UE
            apply_unit_scale=True, global_scale=1.0,
            apply_scale_options="FBX_SCALE_NONE",   # cm scene -> unit factor 1, no node scale
            use_mesh_modifiers=False,
            mesh_smooth_type="FACE",
            add_leaf_bones=False,
            use_armature_deform_only=False,
            primary_bone_axis="Y", secondary_bone_axis="X",
            bake_anim=True,
            bake_anim_use_all_bones=True,
            bake_anim_use_nla_strips=False,
            bake_anim_use_all_actions=True,
            bake_anim_force_startend_keying=True,
            bake_anim_step=1.0,
            bake_anim_simplify_factor=0.0,
            use_tspace=False,
        )
        print(f"{tag} saved {self.blend_path}")
        print(f"{tag} exported {self.fbx_path}")
        self._write_sockets()
        return ok

    def _write_sockets(self):
        """Socket positions for Unreal, in Unreal mesh space (cm): (x, -y, z)."""
        import json
        out = {n: {"bone": b, "ue_mesh_cm": [p.x * CM, -p.y * CM, p.z * CM]}
               for n, (b, p) in self.sockets.items()}
        out["_bones"] = [b[0] for b in self.bones]  # lets Unreal tell if the skeleton changed
        # Bone head positions (Unreal mesh space, cm): a re-proportioned skeleton with the same
        # names still needs a clean re-import.
        out["_bone_heads"] = {b[0]: [round(b[1].x * CM, 2), round(-b[1].y * CM, 2), round(b[1].z * CM, 2)] for b in self.bones}
        path = self.fbx_path.with_suffix(".sockets.json")
        path.write_text(json.dumps(out, indent=2))
        print(f"[{self.name}] sockets -> {path.name}: {list(out)}")


# ---------------------------------------------------------------------------
# Shared toy-biped skeleton (UEFN-mannequin names for matching bones)
# ---------------------------------------------------------------------------
def biped(ch, *, hip_z, chest_z, neck_z, head_top, shoulder_x, shoulder_z, elbow, wrist,
          hand_end, hip_x, knee_z, ankle_z, toe_y):
    """Adds root..head and left limbs, then mirrors them. All values in metres."""
    ch.bone("root", (0, 0, 0), (0, 0, 0.08))
    ch.bone("pelvis", (0, 0, hip_z), (0, 0, hip_z + 0.06), "root")
    mid = (hip_z + 0.06 + chest_z) / 2
    ch.bone("spine_01", (0, 0, hip_z + 0.06), (0, 0, mid), "pelvis")
    ch.bone("spine_02", (0, 0, mid), (0, 0, chest_z), "spine_01")
    ch.bone("neck_01", (0, 0, chest_z), (0, 0, neck_z), "spine_02")
    ch.bone("head", (0, 0, neck_z), (0, 0, head_top), "neck_01")
    ch.bone("clavicle_l", (0.02, 0, shoulder_z), (shoulder_x, 0, shoulder_z), "spine_02")
    ch.bone("upperarm_l", (shoulder_x, 0, shoulder_z), elbow, "clavicle_l")
    ch.bone("lowerarm_l", elbow, wrist, "upperarm_l")
    ch.bone("hand_l", wrist, hand_end, "lowerarm_l")
    ch.bone("thigh_l", (hip_x, 0, hip_z), (hip_x, 0, knee_z), "pelvis")
    ch.bone("calf_l", (hip_x, 0, knee_z), (hip_x, 0.005, ankle_z), "thigh_l")
    ch.bone("foot_l", (hip_x, 0.005, ankle_z), (hip_x, toe_y * 0.6, 0.015), "calf_l")
    ch.bone("ball_l", (hip_x, toe_y * 0.6, 0.015), (hip_x, toe_y, 0.015), "foot_l")
    ch.mirror_bones(["clavicle_l", "upperarm_l", "lowerarm_l", "hand_l",
                     "thigh_l", "calf_l", "foot_l", "ball_l"])


def walk_keys(thigh, calf, arm, bob, extra=None):
    """Standard in-place walk cycle keys (frames 1, quarter, half, 3/4, end)."""
    def contact(s):  # s = +1: left leg forward
        return {
            "thigh_l": [("X", -thigh * s)], "thigh_r": [("X", thigh * s)],
            "calf_l": [("X", 5)], "calf_r": [("X", 5)],
            "foot_l": [("X", thigh * 0.5 * s)], "foot_r": [("X", -thigh * 0.5 * s)],
            "upperarm_l": [("X", arm * s)], "upperarm_r": [("X", -arm * s)],
            "lowerarm_l": [("X", -10)], "lowerarm_r": [("X", -10)],
            "loc:pelvis": (0, 0, 0),
        }

    def passing(s):  # s = +1: right leg passing (lifted)
        lift, plant = ("r", "l") if s > 0 else ("l", "r")
        return {
            f"thigh_{lift}": [("X", -thigh * 0.4)], f"thigh_{plant}": [("X", thigh * 0.1)],
            f"calf_{lift}": [("X", calf)], f"calf_{plant}": [("X", 3)],
            "lowerarm_l": [("X", -10)], "lowerarm_r": [("X", -10)],
            "loc:pelvis": (0, 0, bob),
        }
    return contact, passing
