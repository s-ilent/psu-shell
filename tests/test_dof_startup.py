"""Exercise production startup expansion with both acceptance and release policy."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
config = (root / "core/config.inc").read_text()
expand = config[config.index("static u32 config_effective_features("):config.index("static int config_space(")]
head = r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned u32; typedef unsigned char u8;
#include "core/feature_ids.h"
#include "core/install_dependency.h"
#define PSU_IMAGE_BASE 0x400000u
#define PSU_IMAGE_SIZE 0xab0000u
#include "profiles/executable_identity.h"
'''
body = r'''
int main(void){
 u32 live=1u<<FEATURE_LIVE_GRAPHICS_TEST, debug=1u<<FEATURE_DEBUG, base=(1u<<FEATURE_UI)|(1u<<FEATURE_AUDIO)|(1u<<FEATURE_MODERN_CONTROLLER)|(1u<<FEATURE_SCENE_MSAA), required=live|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_RENDER);
 for(int overlay=0;overlay<2;overlay++)for(int d=0;d<2;d++)for(int l=0;l<2;l++){
  u32 r=base|(d?debug:0)|(l?live:0), e=psu_effective_requested_features(PSU_EXEC_AOTI_OFFLINE,r,overlay,config_effective_features);
  assert((e&(base|debug))==(r&(base|debug)));
#if defined(PSU_DOF_TEST_STARTUP) && PSU_DOF_TEST_STARTUP
  assert((e&required)==required);
#else
  assert(!!(e&live)==(overlay&&d)); /* debug staging enables live graphics without an INI request */
#endif
  assert(psu_effective_requested_features(PSU_EXEC_PSUC,r,overlay,config_effective_features)==0);
  assert(psu_effective_requested_features(PSU_EXEC_UNKNOWN,r,overlay,config_effective_features)==0);
 }
 puts("PASS: 8 overlay/INI combinations, normal requested feature preservation, profile filtering");
}
'''
with tempfile.TemporaryDirectory() as directory:
    p = Path(directory) / "startup.c"
    p.write_text(head + expand + body)
    for mode in (0, 1):
        exe = Path(directory) / f"startup-{mode}"
        subprocess.run(["clang", "-O1", "-g", "-fsanitize=address,undefined", f"-DPSU_DOF_TEST_STARTUP={mode}", "-I", str(root), str(p), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
