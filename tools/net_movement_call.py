"""Send a native UE Python script to the task editor and wait for its matching result."""
import argparse
import json
from pathlib import Path
import time

parser = argparse.ArgumentParser(description=__doc__)
source = parser.add_mutually_exclusive_group(required=True)
source.add_argument('--script', type=Path, help='Execute a standalone script with runpy.')
source.add_argument('--command', type=Path, help='Execute a mailbox command; its result variable is returned.')
args = parser.parse_args()
folder = Path(__file__).resolve().parents[1] / 'Saved/NetMovement'
code = ("import runpy\nrunpy.run_path(" + repr(str(args.script.resolve())) + ")\nresult='Script executed'\n"
        if args.script else args.command.read_text(encoding='utf-8-sig'))
pending = folder / 'command.pending'
pending.write_text(code, encoding='utf-8')
command = folder / 'command.py'
pending.replace(command)
stamp = command.stat().st_mtime_ns
deadline = time.monotonic()+45
while time.monotonic()<deadline:
    response = folder / 'result.json'
    if response.exists():
        result = json.loads(response.read_text(encoding='utf-8'))
        if result['stamp']==stamp:
            print(json.dumps(result, ensure_ascii=False, indent=2))
            raise SystemExit(1 if 'error' in result else 0)
    time.sleep(.15)
raise TimeoutError('UE editor did not complete the matching command in 45 seconds.')
