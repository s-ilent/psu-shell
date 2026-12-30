#!/usr/bin/env python3
"""Minimal stdlib-only client for the PSU Shell debug socket.

One JSON request per line, one JSON response per line. Exit status is 0 when
the server answered ok, 1 for a server error response, and 2 for a transport
or usage error.
"""
import argparse
import json
import socket
import sys

DEFAULT_HOST = "127.0.0.1"
DEFAULT_PORT = 27099


def send_request(host, port, request, timeout=10.0):
    payload = (json.dumps(request, separators=(",", ":")) + "\n").encode("utf-8")
    with socket.create_connection((host, port), timeout=timeout) as connection:
        connection.settimeout(timeout)
        connection.sendall(payload)
        data = bytearray()
        while b"\n" not in data and len(data) < 1024 * 1024:
            chunk = connection.recv(65536)
            if not chunk:
                break
            data.extend(chunk)
    if b"\n" not in data and not data:
        raise RuntimeError("server closed the connection without a response")
    line = bytes(data).split(b"\n", 1)[0]
    try:
        return json.loads(line.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise RuntimeError("server returned invalid JSON: %s" % error) from error


def parse_value(text):
    try:
        return json.loads(text)
    except json.JSONDecodeError:
        return text


def parse_address(text):
    try:
        return int(text, 0)
    except ValueError:
        return text


def parse_field_spec(spec):
    parts = spec.split(",", 2)
    if len(parts) == 3:
        name, offset, field_type = parts
    elif len(parts) == 2:
        name, offset, field_type = "", parts[0], parts[1]
    else:
        raise ValueError("field must be comma separated as [name,]offset,type")
    try:
        offset_value = int(offset, 0)
    except ValueError as error:
        raise ValueError("field offset must be an integer: %r" % offset) from error
    field = {"offset": offset_value, "type": field_type}
    if name:
        field["name"] = name
    return field


def build_parser():
    parser = argparse.ArgumentParser(description="PSU Shell debug socket client")
    parser.add_argument("--host", default=DEFAULT_HOST, help="server host (default %s)" % DEFAULT_HOST)
    parser.add_argument("--port", type=int, default=DEFAULT_PORT, help="server port (default %d)" % DEFAULT_PORT)
    subparsers = parser.add_subparsers(dest="command", required=True)

    subparsers.add_parser("list", help="enumerate windows, sections and fields")
    get_parser = subparsers.add_parser("get", help="read one or more fields")
    get_parser.add_argument("ids", nargs="+", help="field ids")
    set_parser = subparsers.add_parser("set", help="queue one field mutation")
    set_parser.add_argument("id", help="field id")
    set_parser.add_argument("value", help="JSON bool or number (e.g. true, 144, 1.5)")
    mem_parser = subparsers.add_parser("mem-read", help="read bounded process memory")
    mem_parser.add_argument("address", help="hex address (0x...) or number")
    mem_parser.add_argument("length", type=int, help="byte count (at most 4096)")
    subparsers.add_parser("struct-list", help="list named AOTI struct schemas")
    struct_parser = subparsers.add_parser("struct-read", help="read a named schema or explicit fields")
    struct_parser.add_argument("name", nargs="?", help="named schema (camera_core, csd_canvas0, ...)")
    struct_parser.add_argument("--address", help="base address override or explicit base")
    struct_parser.add_argument("--index", type=int, help="optional schema index for base schema names")
    struct_parser.add_argument(
        "--field",
        action="append",
        default=[],
        metavar="[NAME,]OFFSET,TYPE",
        help="explicit field descriptor (repeatable); type is u8..f64, ptr or bytes:N",
    )
    struct_parser.add_argument("--fields-json", help="explicit JSON array of field descriptors")
    subparsers.add_parser("ping", help="liveness check")
    subparsers.add_parser("info", help="minimal server information")
    return parser


def build_request(args):
    if args.command == "list":
        return {"op": "list"}
    if args.command == "get":
        return {"op": "get", "ids": args.ids}
    if args.command == "set":
        return {"op": "set", "id": args.id, "value": parse_value(args.value)}
    if args.command == "mem-read":
        address = parse_address(args.address)
        return {"op": "mem.read", "address": address, "length": args.length}
    if args.command == "struct-list":
        return {"op": "struct.list"}
    if args.command == "struct-read":
        request = {"op": "struct.read"}
        if args.name:
            request["name"] = args.name
        if args.address is not None:
            request["address"] = parse_address(args.address)
        if args.index is not None:
            request["index"] = args.index
        if args.fields_json is not None:
            try:
                fields = json.loads(args.fields_json)
            except json.JSONDecodeError as error:
                raise ValueError("--fields-json is not valid JSON: %s" % error) from error
            if not isinstance(fields, list):
                raise ValueError("--fields-json must be a JSON array")
            request["fields"] = fields
        elif args.field:
            request["fields"] = [parse_field_spec(spec) for spec in args.field]
        if args.name:
            if "fields" in request:
                raise ValueError("named struct-read cannot also pass explicit fields")
        else:
            if "fields" not in request:
                raise ValueError("struct-read requires a schema name or --field/--fields-json")
            if "address" not in request:
                raise ValueError("explicit struct-read requires --address")
        return request
    if args.command == "ping":
        return {"op": "ping"}
    if args.command == "info":
        return {"op": "info"}
    raise ValueError("unsupported command")


def main(argv=None):
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        request = build_request(args)
    except ValueError as error:
        print("error: %s" % error, file=sys.stderr)
        return 2
    try:
        response = send_request(args.host, args.port, request)
    except (OSError, RuntimeError) as error:
        print("error: %s" % error, file=sys.stderr)
        return 2
    print(json.dumps(response, indent=2, sort_keys=False))
    return 0 if response.get("ok") is True else 1


if __name__ == "__main__":
    sys.exit(main())
