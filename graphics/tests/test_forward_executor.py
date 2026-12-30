"""Run the actual forward executor against a mock D3D9 device, plus scheduler tests."""
from pathlib import Path
import shutil, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    tmp=Path(tmp)
    for name in ('graphics_forward_executor.inc','forward_restore_reserve.inc','forward_pending.inc','graphics_forward_texture.inc','forward_texture_policy.inc','forward_vertex.inc','forward_shadow_policy.inc','graphics_forward_shadow.inc'):
        shutil.copyfile(root/'modules'/name,tmp/name)
    (tmp/'graphics_forward_shader.inc').write_text('static void*fw_shader(void*d,u32 kind){(void)d;(void)kind;return &shader;}\nstatic void*fw_shader_material(void*d,u32 kind,u32 pixel){return fw_shader(d,kind);}\n')
    for name in ('forward_executor_test','forward_pending_test','forward_restore_reserve_test','forward_texture_test','forward_shadow_policy_test','forward_shadow_test'):
        shutil.copyfile(root/'tests'/(name+'.c'),tmp/(name+'.c'))
        subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(tmp/(name+'.c')),'-o',str(tmp/name)],check=True)
        subprocess.run([str(tmp/name)],check=True)

