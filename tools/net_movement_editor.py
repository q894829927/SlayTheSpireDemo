"""Task-local UE Python authoring/test mailbox; run with -ExecutePythonScript.

MCP controls PIE and captures UI. Native UE Python authors assets and samples
multiple PIE worlds. No remote Python execution or project setting is enabled.
"""
import json
import time
import traceback
from pathlib import Path
import unreal as u

folder = Path(u.Paths.project_saved_dir()) / 'NetMovement'
folder.mkdir(parents=True, exist_ok=True)
command = folder / 'command.py'
last_stamp = command.stat().st_mtime_ns if command.exists() else 0
next_poll = 0
u.EditorPythonScripting.set_keep_python_script_alive(True)

def poll(dt):
    global last_stamp, next_poll
    if time.monotonic() < next_poll:
        return
    next_poll = time.monotonic() + .15
    if not command.exists() or command.stat().st_mtime_ns == last_stamp:
        return
    last_stamp = command.stat().st_mtime_ns
    try:
        scope = {'u': u, 'json': json, 'result': None}
        exec(compile(command.read_text(encoding='utf-8-sig'), str(command), 'exec'), scope)
        outcome = {'stamp': last_stamp, 'result': scope.get('result')}
    except Exception:
        outcome = {'stamp': last_stamp, 'error': traceback.format_exc()}
    response = folder / 'result.pending'
    response.write_text(json.dumps(outcome, ensure_ascii=False, default=str, indent=2), encoding='utf-8')
    response.replace(folder / 'result.json')

u.nm_editor_handle = u.register_slate_post_tick_callback(poll)
(folder / 'ready.txt').write_text(u.Paths.project_dir(), encoding='utf-8')
