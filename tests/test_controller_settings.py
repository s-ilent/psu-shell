"""D05/D06 mapping, capture, radial and calibration tests, optional x86 COFF checks."""
from _repo import ROOT as _REPO_ROOT
import argparse,subprocess,tempfile
from pathlib import Path
root=_REPO_ROOT
p=argparse.ArgumentParser(description=__doc__);p.add_argument("--zig",type=Path);p.add_argument("--imgui",type=Path,default=root/"third_party/imgui");a=p.parse_args()
with tempfile.TemporaryDirectory() as d:
    d=Path(d)
    for compiler,source,flags in [("clang++","controller_capture.cpp",["-std=c++17"]),("clang++","controller_devices.cpp",["-std=c++17"]),("clang","mc_mapping.c",[]),("clang++","raw_wizard.cpp",["-std=c++17"]),("clang++","stick_calibration.cpp",["-std=c++17"]),("clang","ca_radial.c",[]),("clang","ca_rumble.c",[]),("clang","ca_profiles.c",[]),("clang","input_capture.c",[]),("clang","overlay_com.c",[])]:
        exe=d/Path(source).stem
        subprocess.run([compiler,*flags,"-O1","-g","-fsanitize=address,undefined",str(root/"tests"/source),"-o",str(exe),"-lm"],check=True)
        subprocess.run([str(exe)],check=True)
    subprocess.run(["clang++","-std=c++17","-O1","-g","-fsanitize=address,undefined","-I"+str(a.imgui),str(root/"tests/profile_editor.cpp"),"-o",str(d/"profile_editor")],check=True)
    subprocess.run([str(d/"profile_editor")],check=True)
    for compiler,source,flags in [("clang","config_ini.c",[]),("clang++","plugin_ini.cpp",["-std=c++17"]),("clang++","plugin_ini_writer.cpp",["-std=c++17"])]:
        exe=d/Path(source).stem
        subprocess.run([compiler,*flags,"-O1","-g","-fsanitize=address,undefined",str(root/"tests"/source),"-o",str(exe)],check=True)
        subprocess.run([str(exe)]+([str(root/"psu-fix.ini")] if source=="config_ini.c" else []),check=True)
    subprocess.run(["clang-cl","--target=i686-pc-windows-msvc","/nologo","/c","/O2","/GS-","/TC","/Zl",str(root/"tests/config_ini_x86.c"),"/Fo"+str(d/"config_ini_x86.obj")],check=True)
    subprocess.run(["clang-cl","--target=i686-pc-windows-msvc","/nologo","/c","/O2","/GS-","/TC","/Zl",str(root/"core/config_parse.c"),"/Fo"+str(d/"config_parse.obj")],check=True)
    subprocess.run(["lld-link","/lib","/machine:x86","/def:"+str(root/"profiles/kernel32-x86.def"),"/out:"+str(d/"kernel32.lib")],check=True)
    subprocess.run(["lld-link","/nologo","/dll","/noentry","/machine:x86","/nodefaultlib","/export:parse_test","/export:load_test","/out:"+str(d/"config-boundary.dll"),str(d/"config_ini_x86.obj"),str(d/"config_parse.obj"),str(d/"kernel32.lib")],check=True)
    subprocess.run(["python3",str(root/"tools/generate_ini_memory.py"),"--check"],check=True)
    pointer=d/"debug_pointer"
    subprocess.run(["clang++","-std=c++17","-O0","-I"+str(a.imgui),str(root/"tests/debug_pointer.cpp"),*[str(a.imgui/("imgui"+x+".cpp")) for x in ("","_draw","_widgets","_tables")],"-o",str(pointer)],check=True)
    subprocess.run([str(pointer)],check=True)
    plot=d/"settings_stick_plot"
    subprocess.run(["clang++","-std=c++17","-O0","-g","-fsanitize=address,undefined","-I"+str(root),"-I"+str(a.imgui),str(root/"tests/settings_stick_plot.cpp"),*[str(a.imgui/("imgui"+x+".cpp")) for x in ("","_draw","_widgets","_tables")],"-o",str(plot)],check=True)
    subprocess.run([str(plot)],check=True)
    review=d/"settings_change_review_ui"
    subprocess.run(["clang++","-std=c++17","-O0","-g","-fsanitize=address,undefined","-I"+str(a.imgui),str(root/"tests/settings_change_review_ui.cpp"),*[str(a.imgui/("imgui"+x+".cpp")) for x in ("","_draw","_widgets","_tables")],"-o",str(review)],check=True)
    subprocess.run([str(review)],check=True)
    compact=d/"settings_compact_controls"
    subprocess.run(["clang++","-std=c++17","-O0","-g","-fsanitize=address,undefined","-I"+str(a.imgui),"-I"+str(root/"settings/imgui"),str(root/"tests/test_settings_compact_controls.cpp"),*[str(a.imgui/("imgui"+x+".cpp")) for x in ("","_draw","_widgets","_tables")],str(root/"settings/imgui/misc/cpp/imgui_stdlib.cpp"),"-o",str(compact)],check=True)
    subprocess.run([str(compact)],check=True)
    native_obj=d/"input_lifecycle.obj"
    subprocess.run(["clang-cl","--target=i686-pc-windows-msvc","/nologo","/c","/O2","/GS-","/TC","/Zl","/DPSU_WITH_IMGUI","/DPSU_ZIG_CROSS",str(root/"modules/input_lifecycle.c"),"/Fo"+str(native_obj)],check=True)
    subprocess.run(["clang-cl","--target=i686-pc-windows-msvc","/nologo","/c","/O2","/GS-","/TC","/Zl",str(root/"tests/overlay_capture_x86.c"),"/Fo"+str(d/"overlay_capture_x86.obj")],check=True)
    if a.zig:
        frontend=(root/"debug/imgui_overlay.cpp").read_text()
        start=frontend.index("static PsuCaptureLease capture_lease;")
        end=frontend.index('extern "C" void psu_debug_input_reset',start)
        source=d/"capture_frontend.cpp"
        source.write_text('#include <windows.h>\n#include "core/input_capture.h"\n#include "core/debug_pointer.h"\n'+frontend[start:end]+'void test_publish(HWND w){capture_window=w;psu_capture_publish(&capture_lease,GetTickCount());}\n')
        cpp_obj=d/"capture_frontend.obj"
        subprocess.run([str(a.zig),"c++","-target","x86-windows-gnu","-std=c++17","-O2","-I"+str(root),"-c",str(source),"-o",str(cpp_obj)],check=True)
        for obj,section in ((native_obj,"(sec  0)"),(cpp_obj,"(sec  1)")):
            symbols=subprocess.check_output(["objdump","-t",str(obj)],text=True)
            assert any(section in line and line.endswith(" _psu_debug_capture_requested") for line in symbols.splitlines()),obj
        print("C/MSVC and C++/GNU Windows x86 capture bridge symbol match PASS")
        for source in ("probe_x86.cpp","ui_x86.cpp","monitor_x86.cpp"):
            subprocess.run([str(a.zig),"c++","-target","x86-windows-gnu","-std=c++17","-O2","-I"+str(a.imgui),"-I"+str(root/"settings/imgui"),"-c",str(root/"tests"/source),"-o",str(d/(source+".obj"))],check=True)
        print("Windows x86 probe, UI and display catalog compile PASS")
