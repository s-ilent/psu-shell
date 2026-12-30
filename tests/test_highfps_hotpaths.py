from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess,tempfile
root=_REPO_ROOT
with tempfile.TemporaryDirectory() as d:
    for name in ('test_read_scope','test_callback_reads','test_lod_hotpath','test_font_hotpaths','test_perf_window'):
        exe=Path(d)/name
        subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(root/'tests'/(name+'.c')),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
    # Match the real freestanding proxy's unsigned long u32, not the host typedef.
    subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/c','/O2','/GS-','/Zl','/WX','/TC',str(root/'tests/test_font_hotpaths_abi.c'),'/Fo'+str(Path(d)/'abi.obj')],check=True)
    subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/c','/O2','/GS-','/Zl','/WX','/TC',str(root/'tests/test_perf_window_abi.c'),'/Fo'+str(Path(d)/'perf_abi.obj')],check=True)
    trace=Path(d)/'timeline'
    capture=Path(d)/'capture.bin'
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(root/'tests/test_perf_trace.c'),'-o',str(trace)],check=True)
    subprocess.run([str(trace),str(capture)],check=True)
    subprocess.run(['python3',str(root/'tests/test_export_highfps_timeline.py'),str(capture)],check=True)
    subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/c','/O2','/GS-','/Zl','/WX','/TC',str(root/'tests/test_perf_trace_abi.c'),'/Fo'+str(Path(d)/'trace_abi.obj')],check=True)
    hook=Path(d)/'hooks'
    subprocess.run(['clang','-DPSU_PERF_TRACE=1','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(root/'tests/test_perf_hooks.c'),'-o',str(hook)],check=True)
    subprocess.run([str(hook)],check=True)
    subprocess.run(['python3',str(root/'tests/test_report_highfps_hooks.py')],check=True)
    subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/c','/O2','/GS-','/Zl','/WX','/TC',str(root/'tests/test_perf_hooks_abi.c'),'/Fo'+str(Path(d)/'hooks_abi.obj')],check=True)
