"""Recovered PSU 360 effect controller policies (not a GPU renderer)."""
from dataclasses import dataclass

def dof_profile(mode, render_mode=5, valid_device=True, expected_target=True):
    if mode < 0 or render_mode != 5 or not valid_device or not expected_target:
        return None
    return (.993, 142.857, 1.) if mode == 1 else (.990, 100., .85)

def blur_path(mode, flags, group_count, post=False):
    if post and mode == 1:
        return 'temporal' if not flags & 0xa else None
    if mode != 2 or not (group_count & 0xffff) or flags & 4 or flags & 0x60 == 0x60:
        return None
    if not flags & 0x20: return 'alpha'
    if not flags & 0x40: return 'stencil'
    if not flags & 0x10: return 'separate' # unreachable after gate
    return None

@dataclass
class BlurController:
    mode: int = 2
    opacity: float = .9
    default_mode: int = 2
    default_opacity: float = .9
    flags: int = 1
    override_mode: int = 1
    override_opacity: float = .9
    def request(self, opacity):
        self.override_mode, self.override_opacity = 1, opacity
        self.flags |= 0x80
    def update(self):
        mode, opacity = (self.override_mode, self.override_opacity) if self.flags & 0x80 else (self.default_mode,self.default_opacity)
        if mode != self.mode: self.flags |= 1
        self.mode, self.opacity = mode, opacity
        self.flags &= ~0x80
        return mode, opacity

def capability_flags(flags, word20, word3c, word88, byte_ce, byte_cf):
    flags |= 0x68
    if word20 & 0x800 and word3c & 4:
        flags &= ~0x18
        if word20 & 0x80 and byte_ce: flags &= ~0x20
        if word88 & 5 == 5 and byte_cf: flags &= ~0x40
    return flags