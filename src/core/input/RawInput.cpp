#include "core/input/RawInput.h"

#include <QDebug>

#include <qt_windows.h>

namespace ks {

RawInputFilter::RawInputFilter(EventHandler handler) : m_handler(std::move(handler)) {}

RawInputFilter::~RawInputFilter() = default;

void RawInputFilter::attachTo(quintptr hwnd) {
    m_hwnd = hwnd;
    if (!m_hwnd) {
        return;
    }
    RAWINPUTDEVICE devices[2]{};
    devices[0].usUsagePage = 0x01; // Generic Desktop
    devices[0].usUsage = 0x02;     // Mouse
    devices[0].dwFlags = 0;        // 仅在窗口聚焦时接收
    devices[0].hwndTarget = reinterpret_cast<HWND>(m_hwnd);

    devices[1].usUsagePage = 0x01;
    devices[1].usUsage = 0x06; // Keyboard
    devices[1].dwFlags = 0;
    devices[1].hwndTarget = reinterpret_cast<HWND>(m_hwnd);

    RegisterRawInputDevices(devices, 2, sizeof(RAWINPUTDEVICE));
}

bool RawInputFilter::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) {
    (void)result;
    if (!m_enabled || eventType != "windows_generic_MSG" || !message) {
        return false;
    }

    auto *msg = static_cast<MSG *>(message);
    if (msg->message != WM_INPUT) {
        return false;
    }

    RAWINPUT raw{};
    UINT size = sizeof(raw);
    const UINT read = GetRawInputData(reinterpret_cast<HRAWINPUT>(msg->lParam), RID_INPUT, &raw,
                                      &size, sizeof(RAWINPUTHEADER));
    if (read == static_cast<UINT>(-1) || read == 0) {
        return false;
    }

    if (raw.header.dwType == RIM_TYPEMOUSE) {
        const RAWMOUSE &mouse = raw.data.mouse;
        if (!(mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
            if (mouse.lLastX != 0 || mouse.lLastY != 0) {
                InputEvent event;
                event.type = InputEventType::MouseMove;
                event.timestampNs = qpcNowTicks();
                event.dx = mouse.lLastX;
                event.dy = mouse.lLastY;
                if (m_handler) {
                    m_handler(event);
                }
            }
        }

        const USHORT flags = mouse.usButtonFlags;
        auto emitButton = [this, &raw, flags](int button, bool down) {
            if (inputDebugLogEnabled()) {
                qWarning().nospace() << "[input][raw] mouse dev=0x" << Qt::hex
                                     << reinterpret_cast<quintptr>(raw.header.hDevice)
                                     << " buttonFlags=0x" << flags << " rawButtons=0x"
                                     << raw.data.mouse.ulRawButtons << " -> button=" << button
                                     << (down ? " down" : " up");
            }
            InputEvent event;
            event.type = InputEventType::MouseButton;
            event.timestampNs = qpcNowTicks();
            event.button = button;
            event.down = down;
            if (m_handler) {
                m_handler(event);
            }
        };

        if (flags & RI_MOUSE_LEFT_BUTTON_DOWN) {
            emitButton(0, true);
        }
        if (flags & RI_MOUSE_LEFT_BUTTON_UP) {
            emitButton(0, false);
        }
        if (flags & RI_MOUSE_RIGHT_BUTTON_DOWN) {
            emitButton(1, true);
        }
        if (flags & RI_MOUSE_RIGHT_BUTTON_UP) {
            emitButton(1, false);
        }
        if (flags & RI_MOUSE_MIDDLE_BUTTON_DOWN) {
            emitButton(2, true);
        }
        if (flags & RI_MOUSE_MIDDLE_BUTTON_UP) {
            emitButton(2, false);
        }
        // 鼠标侧键：3 = XBUTTON1（后退），4 = XBUTTON2（前进），与 Qt BackButton/ForwardButton 对应
        if (flags & RI_MOUSE_BUTTON_4_DOWN) {
            emitButton(3, true);
        }
        if (flags & RI_MOUSE_BUTTON_4_UP) {
            emitButton(3, false);
        }
        if (flags & RI_MOUSE_BUTTON_5_DOWN) {
            emitButton(4, true);
        }
        if (flags & RI_MOUSE_BUTTON_5_UP) {
            emitButton(4, false);
        }
        // 滚轮不在此处理：滚轮由投屏画布的 Qt 事件按上下文门控注入（R6）
    } else if (raw.header.dwType == RIM_TYPEKEYBOARD) {
        const RAWKEYBOARD &keyboard = raw.data.keyboard;
        const bool down = (keyboard.Flags & RI_KEY_BREAK) == 0;
        const bool extended = (keyboard.Flags & RI_KEY_E0) != 0;

        int vk = keyboard.VKey;
        // 左右修饰键归一化为通用 VK：键位捕获（Qt）存的是通用 VK_SHIFT/VK_CONTROL/VK_MENU，
        // 注入侧按通用 VK 精确匹配；不归一化会导致 Shift/Ctrl/Alt 绑定永不命中。
        if (vk == VK_LSHIFT || vk == VK_RSHIFT) {
            vk = VK_SHIFT;
        } else if (vk == VK_LCONTROL || vk == VK_RCONTROL) {
            vk = VK_CONTROL;
        } else if (vk == VK_LMENU || vk == VK_RMENU) {
            vk = VK_MENU;
        }

        // 驱动转发的侧键/多媒体键常以未映射键码（0/0xFF）送达：按扫描码推导，
        // 与录制侧 vkFromKeyEvent 的推导一致，否则录制存下的键永远无法命中。
        const char *scanSource = "";
        if (vk == 0 || vk == 0xFF) {
            vk = vkFromScanCode(keyboard.MakeCode, extended);
            scanSource = " (scan E0)";
            if (vk == 0) {
                vk = vkFromScanCode(keyboard.MakeCode, false);
                scanSource = " (scan)";
            }
        }

        if (inputDebugLogEnabled()) {
            qWarning().nospace() << "[input][raw] key dev=0x" << Qt::hex
                                 << reinterpret_cast<quintptr>(raw.header.hDevice) << " vk=0x" << vk
                                 << " make=0x" << static_cast<int>(keyboard.MakeCode) << " flags=0x"
                                 << static_cast<int>(keyboard.Flags)
                                 << (down ? " down" : " up") << scanSource;
        }
        if (vk == 0 || vk == 0xFF) {
            return false;
        }

        InputEvent event;
        event.type = InputEventType::Key;
        event.timestampNs = qpcNowTicks();
        event.vk = vk;
        event.down = down;
        if (m_handler) {
            m_handler(event);
        }
    }

    return false;
}

QPoint RawInputFilter::cursorClientPos() const {
    if (!m_hwnd) {
        return {};
    }
    POINT pos{};
    if (!GetCursorPos(&pos)) {
        return {};
    }
    ScreenToClient(reinterpret_cast<HWND>(m_hwnd), &pos);
    return QPoint(pos.x, pos.y);
}

} // namespace ks
