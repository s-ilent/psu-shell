#pragma once
#include <cstdint>

namespace psuset
{
// Native PSU binding tokens correspond to physical DirectInput scan codes.
// WM_KEYDOWN lParam supplies the set-1 scan code and an extended-key bit.
// Pause and Print Screen need virtual-key normalization on Windows.
inline const char* keyboard_token(unsigned scan, bool extended, unsigned vk)
{
    if (vk == 0x13)
        return "PAUSE";
    if (vk == 0x2c)
        return "SYSRQ";
    if (vk == 0x90)
        return "NUMLOCK";
    if (scan > 0x7f)
        return nullptr;
    switch (scan | (extended ? 0x80 : 0))
    {
    case 0x01:
        return "ESCAPE";
    case 0x02:
        return "1";
    case 0x03:
        return "2";
    case 0x04:
        return "3";
    case 0x05:
        return "4";
    case 0x06:
        return "5";
    case 0x07:
        return "6";
    case 0x08:
        return "7";
    case 0x09:
        return "8";
    case 0x0a:
        return "9";
    case 0x0b:
        return "0";
    case 0x0c:
        return "MINUS";
    case 0x0d:
        return "EQUALS";
    case 0x0e:
        return "BACK";
    case 0x0f:
        return "TAB";
    case 0x10:
        return "Q";
    case 0x11:
        return "W";
    case 0x12:
        return "E";
    case 0x13:
        return "R";
    case 0x14:
        return "T";
    case 0x15:
        return "Y";
    case 0x16:
        return "U";
    case 0x17:
        return "I";
    case 0x18:
        return "O";
    case 0x19:
        return "P";
    case 0x1a:
        return "LBRACKET";
    case 0x1b:
        return "RBRACKET";
    case 0x1c:
        return "RETURN";
    case 0x1d:
        return "LCONTROL";
    case 0x1e:
        return "A";
    case 0x1f:
        return "S";
    case 0x20:
        return "D";
    case 0x21:
        return "F";
    case 0x22:
        return "G";
    case 0x23:
        return "H";
    case 0x24:
        return "J";
    case 0x25:
        return "K";
    case 0x26:
        return "L";
    case 0x27:
        return "SEMICOLON";
    case 0x28:
        return "APOSTROPHE";
    case 0x29:
        return "GRAVE";
    case 0x2a:
        return "LSHIFT";
    case 0x2b:
        return "BACKSLASH";
    case 0x2c:
        return "Z";
    case 0x2d:
        return "X";
    case 0x2e:
        return "C";
    case 0x2f:
        return "V";
    case 0x30:
        return "B";
    case 0x31:
        return "N";
    case 0x32:
        return "M";
    case 0x33:
        return "COMMA";
    case 0x34:
        return "PERIOD";
    case 0x35:
        return "SLASH";
    case 0x36:
        return "RSHIFT";
    case 0x37:
        return "MULTIPLY";
    case 0x38:
        return "LMENU";
    case 0x39:
        return "SPACE";
    case 0x3a:
        return "CAPITAL";
    case 0x3b:
        return "F1";
    case 0x3c:
        return "F2";
    case 0x3d:
        return "F3";
    case 0x3e:
        return "F4";
    case 0x3f:
        return "F5";
    case 0x40:
        return "F6";
    case 0x41:
        return "F7";
    case 0x42:
        return "F8";
    case 0x43:
        return "F9";
    case 0x44:
        return "F10";
    case 0x45:
        return "NUMLOCK";
    case 0x46:
        return "SCROLL";
    case 0x47:
        return "NUMPAD7";
    case 0x48:
        return "NUMPAD8";
    case 0x49:
        return "NUMPAD9";
    case 0x4a:
        return "SUBTRACT";
    case 0x4b:
        return "NUMPAD4";
    case 0x4c:
        return "NUMPAD5";
    case 0x4d:
        return "NUMPAD6";
    case 0x4e:
        return "ADD";
    case 0x4f:
        return "NUMPAD1";
    case 0x50:
        return "NUMPAD2";
    case 0x51:
        return "NUMPAD3";
    case 0x52:
        return "NUMPAD0";
    case 0x53:
        return "DECIMAL";
    case 0x56:
        return "OEM_102";
    case 0x57:
        return "F11";
    case 0x58:
        return "F12";
    case 0x70:
        return "KANA";
    case 0x73:
        return "ABNT_C1";
    case 0x79:
        return "CONVERT";
    case 0x7b:
        return "NOCONVERT";
    case 0x7d:
        return "YEN";
    case 0x7e:
        return "ABNT_C2";
    case 0x8d:
        return "NUMPADEQUAL";
    case 0x90:
        return "PREVTRACK";
    case 0x91:
        return "AT";
    case 0x92:
        return "COLON";
    case 0x93:
        return "UNDERLINE";
    case 0x94:
        return "KANJI";
    case 0x95:
        return "STOP";
    case 0x96:
        return "AX";
    case 0x97:
        return "UNLABELED";
    case 0x9c:
        return "NUMPADENTER";
    case 0x9d:
        return "RCONTROL";
    case 0xb5:
        return "DIVIDE";
    case 0xb7:
        return "SYSRQ";
    case 0xb8:
        return "RMENU";
    case 0xc5:
        return "PAUSE";
    case 0xc7:
        return "HOME";
    case 0xc8:
        return "UP";
    case 0xc9:
        return "PRIOR";
    case 0xcb:
        return "LEFT";
    case 0xcd:
        return "RIGHT";
    case 0xcf:
        return "END";
    case 0xd0:
        return "DOWN";
    case 0xd1:
        return "NEXT";
    case 0xd2:
        return "INSERT";
    case 0xd3:
        return "DELETE";
    case 0xdd:
        return "APPS";
    default:
        return nullptr;
    }
}
struct KeyboardListen
{
    int row = -1;
    std::uint64_t started = 0;
    void cancel()
    {
        row = -1;
    }
    void begin(int index, std::uint64_t now)
    {
        row = index;
        started = now;
    }
    bool active(std::uint64_t now)
    {
        if (row >= 0 && now - started >= 10000)
            cancel();
        return row >= 0;
    }
};
} // namespace psuset
