"""Record actual PIE frames through the UE MCP Slate renderer, including occluded windows."""
import argparse
import asyncio
import base64
import json
import re
import subprocess
import sys
import time
from pathlib import Path
import httpx
from mcp import ClientSession
from mcp.client.streamable_http import streamable_http_client


async def record(args):
    args.output.parent.mkdir(parents=True,exist_ok=True)
    frames=args.output.with_suffix('')
    frames.mkdir(exist_ok=True)
    async with httpx.AsyncClient(trust_env=False,timeout=120) as client, streamable_http_client(
            'http://127.0.0.1:8000/mcp',http_client=client,terminate_on_close=False) as (read,write,_):
        async with ClientSession(read,write) as session:
            await session.initialize()

            async def call(name,arguments):
                response=await session.call_tool('call_tool',{'toolset_name':'SlateInspectorToolset.SlateInspectorToolset','tool_name':name,'arguments':arguments})
                assert not response.isError, response
                return json.loads(response.content[0].text)['returnValue']

            snapshot=await call('Snapshot',{'ref':'','maxDepth':0,'bIncludeSourceLocations':False})
            line=next(line for line in snapshot.splitlines() if args.window in line)
            ref=re.search(r'\[ref=([^]]+)\]',line).group(1)
            times=[];start=time.perf_counter()
            while time.perf_counter()-start<args.seconds:
                frame=await call('Screenshot',{'ref':ref})
                assert frame['mimeType']=='image/png' and frame['data'],'PIE 没有返回实际画面'
                times.append(time.perf_counter()-start)
                (frames/f'{len(times)-1:05}.png').write_bytes(base64.b64decode(frame['data']))
                if len(times)==1:
                    (frames/'ready.txt').write_text(ref,encoding='utf-8')
                    if args.script:
                        subprocess.run([sys.executable,'tools/net_movement_call.py','--script',str(args.script)],check=True)
                await asyncio.sleep(max(0,1/args.fps-(time.perf_counter()-start-times[-1])))
    manifest=[]
    for i,t in enumerate(times):
        manifest.append(f"file '{i:05}.png'\nduration {(times[i+1]-t) if i+1<len(times) else 1/args.fps:.6f}")
    concat=frames/'frames.txt';concat.write_text('\n'.join(manifest)+'\n',encoding='utf-8')
    subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-f','concat','-safe','0','-i',str(concat),
                    '-vf','pad=ceil(iw/2)*2:ceil(ih/2)*2','-r','30','-c:v','libx264','-crf','21','-pix_fmt','yuv420p',str(args.output)],check=True)
    info={'frames':len(times),'seconds':times[-1]-times[0],'actual_capture_fps':(len(times)-1)/(times[-1]-times[0]),
          'source':'UE MCP Slate Screenshot；按实际采集时间编码，重复帧填充到 30fps，不生成中间动作','window':line}
    args.output.with_suffix('.capture.json').write_text(json.dumps(info,ensure_ascii=False,indent=2),encoding='utf-8')
    print(json.dumps(info,ensure_ascii=False))


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--seconds',type=float,default=34)
    parser.add_argument('--fps',type=float,default=20)
    parser.add_argument('--window',default='NetMode: Client 1')
    parser.add_argument('--script',type=Path,help='首帧之后立即启动的 UE 验证脚本')
    asyncio.run(record(parser.parse_args()))
