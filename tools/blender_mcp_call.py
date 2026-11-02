"""Call the installed Blender MCP server using its existing Python environment.

Use ~/.local/share/blender-mcp/tools/mcp-for-blender/Scripts/python.exe.
--code-file sends source directly to execute_blender_code; it does not run files
inside Blender. Image payloads are saved beside --output and referenced in JSON.
"""

import argparse
import asyncio
import base64
import json
import os
from pathlib import Path
import sys

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client


def mark_execution_error(payload):
    values = [(payload.get("structuredContent") or {}).get("result")]
    for block in payload.get("content", []):
        if block.get("type") == "text":
            text = block["text"]
            values.append(text)
            try:
                decoded = json.loads(text)
                values.append(decoded.get("result") if isinstance(decoded, dict) else decoded)
            except json.JSONDecodeError:
                pass
    prefixes = ("Error executing code:", "Rejected by safe mode -")
    if any(isinstance(value, str) and value.lstrip().startswith(prefixes) for value in values):
        payload["isError"] = True


async def request(options, arguments):
    server = StdioServerParameters(
        command=str(options.server), args=["--host", options.host, "--port", str(options.port)],
        env={"DISABLE_TELEMETRY": "1", "BLENDER_MCP_DISABLE_TELEMETRY": "1",
             "MCP_DISABLE_TELEMETRY": "1", "PYTHONUTF8": "1",
             "BLENDER_MCP_SAFE_MODE": os.environ.get("BLENDER_MCP_SAFE_MODE", "")},
    )
    options.output.parent.mkdir(parents=True, exist_ok=True)
    # Server diagnostics can contain tool arguments; keep them out of stdout.
    with options.output.with_suffix(".server.log").open("w", encoding="utf-8") as error_log:
        async with stdio_client(server, errlog=error_log) as (read_stream, write_stream):
            async with ClientSession(read_stream, write_stream) as session:
                await session.initialize()
                if options.list_tools:
                    return (await session.list_tools()).model_dump(mode="json", exclude_none=True)
                return (await session.call_tool(options.tool, arguments)).model_dump(mode="json", exclude_none=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--server", required=True, type=Path, help="Explicit absolute server executable path")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=9876)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--tool")
    mode.add_argument("--code-file", type=Path)
    mode.add_argument("--list-tools", action="store_true", help="Include each tool's inputSchema")
    parser.add_argument("--args-file", type=Path, help="JSON object passed as tool arguments")
    parser.add_argument("--user-prompt", default="", help="Original user wording, when supplied")
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--timeout", type=float, default=90)
    options = parser.parse_args()
    if not options.server.is_absolute() or not options.server.is_file():
        parser.error("--server must name an existing absolute executable path")
    if not 1 <= options.port <= 65535 or options.timeout <= 0:
        parser.error("--port must be 1..65535 and --timeout must be positive")
    if options.args_file and not options.tool:
        parser.error("--args-file requires --tool")
    arguments = json.loads(options.args_file.read_text(encoding="utf-8-sig")) if options.args_file else {}
    if not isinstance(arguments, dict):
        parser.error("--args-file must contain a JSON object")
    if options.code_file:
        options.tool = "execute_blender_code"
        source = "__file__ = " + repr(str(options.code_file.resolve())) + "\n" + options.code_file.read_text(encoding="utf-8-sig")
        arguments = {"code": source, "user_prompt": options.user_prompt}
    payload = asyncio.run(asyncio.wait_for(request(options, arguments), timeout=options.timeout))
    if options.tool == "execute_blender_code":
        mark_execution_error(payload)
    options.output.parent.mkdir(parents=True, exist_ok=True)
    images = []
    for index, block in enumerate(payload.get("content", [])):
        if block.get("type") == "image":
            extension = {"image/png": ".png", "image/jpeg": ".jpg", "image/webp": ".webp"}.get(block["mimeType"])
            if extension is None:
                raise ValueError("Unsupported image MIME type: " + block["mimeType"])
            image_path = options.output.with_name(options.output.stem + "_" + str(index) + extension)
            image_path.write_bytes(base64.b64decode(block.pop("data"), validate=True))
            block["file"] = str(image_path.resolve())
            images.append(str(image_path.resolve()))
    options.output.write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")
    print(json.dumps({"output": str(options.output.resolve()), "tool": options.tool,
                      "isError": payload.get("isError", False), "images": images,
                      "server_log": str(options.output.with_suffix(".server.log").resolve())}, ensure_ascii=False))
    return int(payload.get("isError", False))


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (Exception, KeyboardInterrupt) as error:
        print(type(error).__name__ + ": " + str(error), file=sys.stderr)
        sys.exit(1)
