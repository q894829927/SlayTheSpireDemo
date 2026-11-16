"""Compare every FootOut frame before/after FBX, including the full Loop tail.

Run in the source editor after retarget_net_movement_footout.py, then in the demo
editor after install_net_movement_footout.py. Does not modify any asset.
"""
import json
import math
from pathlib import Path
import unreal as u

OUT = Path('E:/UE_DEMO/SlayTheSpireDemo/Saved/NetMovement/FootOutRepair')
OUT.mkdir(exist_ok=True)
BONES = ['pelvis', 'thigh_l', 'calf_l', 'foot_l', 'ball_l', 'thigh_r', 'calf_r', 'foot_r', 'ball_r']
NAMES = {'Enter': 'Into_Sprint_Lfoot', 'Loop': 'Loop', 'ExitStand': 'Out_Idle_Stand',
         'ExitRun': 'Out_Moving_Run', 'ExitCrouch': 'Out_Idle_Crouch'}


def sample(clip, mesh):
    frames = u.AnimationLibrary.get_num_frames(clip)
    length = u.AnimationLibrary.get_sequence_length(clip)
    options = u.AnimPoseEvaluationOptions()
    options.optional_skeletal_mesh = mesh
    options.incorporate_root_motion_into_pose = False
    poses = []
    for frame in range(frames + 1):
        pose = u.AnimPoseExtensions.get_anim_pose_at_time(clip, frame * length / frames, options)
        root = u.AnimPoseExtensions.get_bone_pose(pose, 'root', u.AnimPoseSpaces.WORLD).translation
        bones = {}
        for bone in BONES:
            p = u.AnimPoseExtensions.get_bone_pose(pose, bone, u.AnimPoseSpaces.WORLD).translation - root
            bones[bone] = [p.x, p.y, p.z]
        poses.append(bones)
    return {'frames': frames, 'seconds': length, 'poses': poses}


if 'SlayTheSpireDemo' not in u.Paths.get_project_file_path():
    source = '/Game/Characters/UEFN_Mannequin'
    sm = u.load_asset(source + '/Meshes/SKM_UEFN_Mannequin')
    tm = u.load_asset('/Game/Characters/UE5_Mannequins/Meshes/SKM_Manny_Simple')
    data = {}
    for name, suffix in NAMES.items():
        original = u.load_asset(source + '/Animations/Slide/M_Relaxed_Slide_FootOut_' + suffix)
        target = next(a.get_asset() for a in u.nm_footout_copies if a.get_asset().get_name().startswith(original.get_name()))
        data[name] = {'source': sample(original, sm), 'native': sample(target, tm)}
    (OUT / 'pose-reference.json').write_text(json.dumps(data, separators=(',', ':')), encoding='utf-8')
else:
    data = json.loads((OUT / 'pose-reference.json').read_text(encoding='utf-8'))
    root = '/Game/SlayTheSpireDemo/NetMovement/Characters/Manny'
    mesh = u.load_asset(root + '/Meshes/SKM_Manny_Simple')
    report = {'passed': True, 'checks': [], 'clips': {}}

    def check(ok, label):
        report['checks'].append({'检查': label, '通过': bool(ok)})
        report['passed'] &= bool(ok)

    for name in NAMES:
        clip = u.load_asset(root + '/Anims/Slide/AS_NMFootOut_' + name)
        actual = sample(clip, mesh)
        original, native = data[name]['source'], data[name]['native']
        check(actual['frames'] == original['frames'] and abs(actual['seconds'] - original['seconds']) < .001,
              name + ' 保留源动画的全部帧和时长')
        native_error = max(math.dist(a[b], n[b]) for a, n in zip(actual['poses'], native['poses']) for b in BONES)
        check(native_error < .01, name + ' 全帧腿骨位置与原生重定向结果一致')
        foot_error = max(math.dist(a[b][:2], s[b][:2]) for a, s in zip(actual['poses'], original['poses']) for b in ['foot_l', 'foot_r'])
        check(foot_error < 15, name + ' 双脚相对根骨的平面偏差小于 15 cm，无累计拖拽')
        report['clips'][name] = {'frames': actual['frames'], 'seconds': actual['seconds'],
                                'max_native_import_error_cm': native_error, 'max_source_foot_xy_error_cm': foot_error}
        if name == 'Loop':
            seam = max(math.dist(actual['poses'][0][b], actual['poses'][-1][b]) for b in BONES)
            check(seam < 5, 'Loop 首尾腿骨位置差小于 5 cm，末段没有翻折到身后')
            report['loop_seam_cm'] = seam
            report['loop_at_12_1_seconds'] = actual['poses'][363]
    (OUT / 'full-pose-validation.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    assert report['passed'], report['checks']
