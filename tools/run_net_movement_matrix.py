"""Drive the actual UE MCP PIE sessions; preserve editor play settings and save raw evidence."""
import argparse
import asyncio
import json
import subprocess
import sys
import time
from pathlib import Path
import httpx
from mcp import ClientSession
from mcp.client.streamable_http import streamable_http_client

ROOT=Path(__file__).resolve().parents[1]
SAVED=ROOT/'Saved/NetMovement'


async def main(args):
    SAVED.mkdir(exist_ok=True)
    head=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip()
    scope={'containerName':'Editor','categoryName':'LevelEditor','sectionName':'PlayIn'}
    fields=['PlayNetMode','PlayNumberOfClients','RunUnderOneProcess','bLaunchSeparateServer','NewWindowWidth','NewWindowHeight']
    config='ConfigSettingsToolset.ConfigSettingsToolset'; app='EditorToolset.EditorAppToolset'
    async with httpx.AsyncClient(trust_env=False,timeout=120) as client, streamable_http_client(
            'http://127.0.0.1:8000/mcp',http_client=client,terminate_on_close=False) as (read,write,_):
        async with ClientSession(read,write) as session:
            await session.initialize()

            async def call(toolset,name,arguments):
                response=await session.call_tool('call_tool',{'toolset_name':toolset,'tool_name':name,'arguments':arguments})
                assert not response.isError,response
                return json.loads(response.content[0].text)['returnValue']

            async def ue(code):
                path=SAVED/'matrix-command.py';path.write_text(code,encoding='utf-8')
                proc=await asyncio.create_subprocess_exec(sys.executable,str(ROOT/'tools/net_movement_call.py'),'--command',str(path),cwd=ROOT,stdout=asyncio.subprocess.PIPE,stderr=asyncio.subprocess.STDOUT)
                output,_=await proc.communicate()
                assert proc.returncode==0,output.decode('utf-8')

            original=json.loads(await call(config,'GetSectionPropertyValues',{**scope,'propertyNames':fields}))
            await ue("assert not u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(), '先结束已有 PIE'\nassert 'L_NetMovementLab' in u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world().get_path_name()\nresult=True")
            summaries=[]
            try:
                topologies=['dedicated','listen'] if args.topology=='both' else [args.topology]
                for topology in topologies:
                    settings=dict(original,PlayNetMode='PIE_Client' if topology=='dedicated' else 'PIE_ListenServer',PlayNumberOfClients=2,
                                  RunUnderOneProcess=True,bLaunchSeparateServer=False,NewWindowWidth=960,NewWindowHeight=640)
                    await call(config,'SetSectionProperties',{**scope,'propertiesJson':json.dumps(settings)})
                    for value in args.profiles.split(','):
                        rtt,loss=map(int,value.split(':')); profile={'rtt':rtt,'loss':loss,'head':head}
                        if args.drop_entry:profile['drop_entry']=True
                        suffix='-entry-loss' if args.drop_entry else ''
                        report_path=SAVED/f'p3-{topology}-{rtt}-{loss}{suffix}.json'
                        before=report_path.stat().st_mtime_ns if report_path.exists() else 0
                        trace=None
                        if args.trace and topology=='dedicated' and (rtt,loss)==(200,3):
                            trace=SAVED/f'net-movement-{head[:8]}-{time.strftime("%Y%m%d-%H%M%S")}.utrace'
                            await ue(f"w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()\nu.SystemLibrary.execute_console_command(w,'Trace.File {trace.as_posix()} cpu,frame,net,bookmark')\nu.SystemLibrary.execute_console_command(w,'NetTrace.SetTraceVerbosity 2')\nresult=True")
                        print(f'START {topology} RTT={rtt}ms loss={loss}%',flush=True)
                        await call(app,'StartPIE',{'options':{'bSimulate':False,'playMode':'PlayMode_InEditorFloating','warmupSeconds':3}})
                        try:
                            await ue(f"u.nm_network_profile={profile!r}\nimport runpy\nrunpy.run_path({str(ROOT/'tools/validate_net_movement_p3.py')!r})\nresult=True")
                            deadline=time.monotonic()+70
                            while not report_path.exists() or report_path.stat().st_mtime_ns==before:
                                assert time.monotonic()<deadline,'PIE 回归没有在 70 秒内完成'
                                await asyncio.sleep(.5)
                            report=json.loads(report_path.read_text(encoding='utf-8'))
                            summary={k:report[k] for k in ('scope','passed','topology','profile','correction_count','max_correction_cm','fps','max_saved_moves','final_position_error_cm')}
                            summary['rtt_ms_mean']=sum(s['rtt_ms'] for s in report['samples'])/max(1,len(report['samples']))
                            summaries.append(summary)
                            print(json.dumps(summary,ensure_ascii=False),flush=True)
                            assert report['passed'],report['error']
                        finally:
                            await ue("if hasattr(u,'nm_p3_handle'):\n u.unregister_slate_post_tick_callback(u.nm_p3_handle)\n del u.nm_p3_handle\nresult=True")
                            await call(app,'StopPIE',{})
                            if trace:
                                await ue("w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()\nu.SystemLibrary.execute_console_command(w,'Trace.Stop')\nu.SystemLibrary.execute_console_command(w,'NetTrace.SetTraceVerbosity 0')\nresult=True")
                                (SAVED/'p3-trace.json').write_text(json.dumps({'trace':str(trace),'profile':profile,'head':head},indent=2),encoding='utf-8')
            finally:
                await call(config,'SetSectionProperties',{**scope,'propertiesJson':json.dumps(original)})
                await ue("w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()\nu.SystemLibrary.execute_console_command(w,'NetEmulation.Off')\nu.SystemLibrary.execute_console_command(w,f't.MaxFPS {u.nm_saved_maxfps}')\nu.get_default_object(u.load_class(None,'/Script/UnrealEd.EditorPerformanceSettings')).set_editor_property('bThrottleCPUWhenNotForeground',u.nm_saved_throttle)\nresult=True")
                suffix='-entry-loss' if args.drop_entry else ''
                (SAVED/f'p3-matrix-{args.topology}{suffix}.json').write_text(json.dumps(summaries,ensure_ascii=False,indent=2),encoding='utf-8')


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--topology',choices=['dedicated','listen','both'],default='both')
    parser.add_argument('--profiles',default='0:0,100:0,200:0,200:3,500:10')
    parser.add_argument('--trace',action='store_true',help='采集专用服务器 200ms / 3%% 丢包的 CPU 与网络 trace')
    parser.add_argument('--drop-entry',action='store_true',help='定向丢弃起滑首包及其后 50ms 移动包，验证输入边界重发')
    asyncio.run(main(parser.parse_args()))
