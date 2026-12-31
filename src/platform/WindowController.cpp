#include "WindowController.h"

#include <QDebug>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <QStyleHints>
#include <QTimer>
#include <QWindow>

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwmapi.h>

namespace {
// 未在旧 SDK 中声明的 DWM 常量
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWA_SYSTEMBACKDROP_TYPE
#define DWMWA_SYSTEMBACKDROP_TYPE 38
#endif

// SetWindowCompositionAttribute 的 Acrylic 回退（user32 动态取址）
struct AccentPolicy {
    DWORD AccentState;
    DWORD AccentFlags;
    DWORD GradientColor;
    DWORD AnimationId;
};
struct WindowCompositionAttribData {
    DWORD Attrib;
    PVOID pvData;
    SIZE_T cbData;
};
using SetWindowCompositionAttributeFn = BOOL(WINAPI *)(HWND, WindowCompositionAttribData *);
} // namespace
#endif

WindowController::WindowController(const QString &settingsPath, QObject *parent)
    : QObject(parent)
    , m_settingsPath(settingsPath)
{
    QSettings s(m_settingsPath, QSettings::IniFormat);
    if (s.contains(QStringLiteral("window/pinMode")))
        m_pinMode = qBound(0, s.value(QStringLiteral("window/pinMode")).toInt(), 2);
    else if (s.value(QStringLiteral("window/pinnedTop"), false).toBool())
        m_pinMode = 1;
    m_locked = s.value(QStringLiteral("window/locked"), false).toBool();
}

void WindowController::attachWindow(QObject *window)
{
    QWindow *w = qobject_cast<QWindow *>(window);
    if (!w)
        return;
    m_window = w;
    w->winId(); // 确保原生窗口已创建

    QSettings s(m_settingsPath, QSettings::IniFormat);
    const QRect r = s.value(QStringLiteral("window/geometry")).toRect();
    if (r.width() >= 200 && r.height() >= 200) {
        bool visibleOnSomeScreen = false;
        const auto screens = QGuiApplication::screens();
        for (QScreen *sc : screens) {
            if (sc->availableGeometry().intersects(r)) {
                visibleOnSomeScreen = true;
                break;
            }
        }
        if (visibleOnSomeScreen)
            w->setGeometry(r);
    }

    if (!m_saveTimer) {
        m_saveTimer = new QTimer(this);
        m_saveTimer->setSingleShot(true);
        m_saveTimer->setInterval(400);
        connect(m_saveTimer, &QTimer::timeout, this, &WindowController::saveGeometryNow);
    }
    auto schedule = [this]() { scheduleGeometrySave(); };
    connect(w, &QWindow::xChanged, this, schedule);
    connect(w, &QWindow::yChanged, this, schedule);
    connect(w, &QWindow::widthChanged, this, schedule);
    connect(w, &QWindow::heightChanged, this, schedule);

    // 贴桌面模式：失焦时压回底层
    connect(w, &QWindow::activeChanged, this, [this, w]() {
        if (!w->isActive() && m_pinMode == 2)
            applyZOrder();
    });
    connect(w, &QWindow::visibleChanged, this, [this](bool visible) {
        if (visible) {
            applyZOrder();
            applyBackdrop();
        }
    });

    applyZOrder();
    applyBackdrop();
}

bool WindowController::startMove(QObject *window)
{
    if (m_locked)
        return false;
    QWindow *w = qobject_cast<QWindow *>(window);
    if (!w)
        w = m_window;
    return w ? w->startSystemMove() : false;
}

bool WindowController::startResize(QObject *window, int edges)
{
    if (m_locked)
        return false;
    QWindow *w = qobject_cast<QWindow *>(window);
    if (!w)
        w = m_window;
    return w ? w->startSystemResize(Qt::Edges(edges)) : false;
}

void WindowController::setPinMode(int mode)
{
    if (mode < 0 || mode > 2)
        mode = 0;
    if (mode != m_pinMode) {
        m_pinMode = mode;
        QSettings s(m_settingsPath, QSettings::IniFormat);
        s.setValue(QStringLiteral("window/pinMode"), m_pinMode);
        s.remove(QStringLiteral("window/pinnedTop"));
        emit pinModeChanged();
        emit glassChanged();
        qInfo() << "pin mode:" << m_pinMode;
    }
    // 同模式下也重应用一次（窗口显示后 / 提醒关闭后恢复 z-order 与毛玻璃）
    applyZOrder();
    applyBackdrop();
}

void WindowController::setLocked(bool locked)
{
    if (m_locked == locked)
        return;
    m_locked = locked;
    QSettings s(m_settingsPath, QSettings::IniFormat);
    s.setValue(QStringLiteral("window/locked"), m_locked);
    emit lockedChanged();
    qInfo() << "window locked:" << m_locked;
}

void WindowController::showWindow()
{
    if (!m_window)
        return;
    m_window->show();
    m_window->raise();
    m_window->requestActivate();
    applyZOrder();
}

void WindowController::hideWindow()
{
    if (m_window)
        m_window->hide();
}

void WindowController::bringToFront()
{
    if (!m_window)
        return;
    m_window->show();
    m_window->raise();
    m_window->requestActivate();
#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(m_window->winId());
    if (hwnd) {
        ShowWindow(hwnd, SW_SHOW);
        SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        BringWindowToTop(hwnd);
        SetForegroundWindow(hwnd);
        FLASHWINFO fwi{};
        fwi.cbSize = sizeof(fwi);
        fwi.hwnd = hwnd;
        fwi.dwFlags = FLASHW_ALL;
        fwi.uCount = 3;
        fwi.dwTimeout = 0;
        FlashWindowEx(&fwi);
    }
#endif
    qInfo() << "reminder bringToFront pinMode=" << m_pinMode;
}

void WindowController::applyZOrder()
{
#ifdef Q_OS_WIN
    if (!m_window)
        return;
    HWND hwnd = reinterpret_cast<HWND>(m_window->winId());
    if (!hwnd)
        return;
    const UINT flags = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE;
    if (m_pinMode == 1) {
        SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, flags);
    } else if (m_pinMode == 2) {
        SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, flags);
        SetWindowPos(hwnd, HWND_BOTTOM, 0, 0, 0, 0, flags);
    } else {
        SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, flags);
    }
#endif
}

void WindowController::applyBackdrop()
{
#ifdef Q_OS_WIN
    if (!m_window)
        return;
    HWND hwnd = reinterpret_cast<HWND>(m_window->winId());
    if (!hwnd)
        return;

    const bool on = (m_pinMode == 2);
    // 圆角统一由 QML 卡片自绘（桌面模式为 22px 的大圆角）。若交给 DWM 按系统固定半径裁剪，
    // 会先把窗口切成小圆角，QML 的大圆角就看不出来；因此始终 DWMWCP_DONOTROUND。
    const int corner = 1; // DWMWCP_DONOTROUND
    DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));

    if (on) {
        // 桌面模式：真实透明。DWM 的 Acrylic/Transient 材质会给整窗垫一层不透明底色，
        // 桌面内容透不出来；这里关掉系统材质与旧版 Acrylic，交给 QQuickWindow
        // 的每像素 alpha 直接透出桌面，透明度由 QML Theme.glass 配色控制。
        int none = 1; // DWMSBT_NONE
        DwmSetWindowAttribute(hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &none, sizeof(none));
        MARGINS zero = {0, 0, 0, 0};
        DwmExtendFrameIntoClientArea(hwnd, &zero);
        auto proc = reinterpret_cast<SetWindowCompositionAttributeFn>(
            GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetWindowCompositionAttribute"));
        if (proc) {
            AccentPolicy policy{};
            policy.AccentState = 0; // ACCENT_DISABLED：纯 alpha 透明，不垫任何系统材质
            WindowCompositionAttribData data{};
            data.Attrib = 19; // WCA_ACCENT_POLICY
            data.pvData = &policy;
            data.cbData = sizeof(policy);
            proc(hwnd, &data);
        }
        m_backdropMethod = QStringLiteral("alpha-transparent");
        qInfo() << "glass backdrop:" << m_backdropMethod;
    } else {
        int none = 1; // DWMSBT_NONE
        DwmSetWindowAttribute(hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &none, sizeof(none));
        MARGINS zero = {0, 0, 0, 0};
        DwmExtendFrameIntoClientArea(hwnd, &zero);
        auto proc = reinterpret_cast<SetWindowCompositionAttributeFn>(
            GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetWindowCompositionAttribute"));
        if (proc) {
            AccentPolicy policy{};
            policy.AccentState = 0; // ACCENT_DISABLED
            WindowCompositionAttribData data{};
            data.Attrib = 19;
            data.pvData = &policy;
            data.cbData = sizeof(policy);
            proc(hwnd, &data);
        }
        m_backdropMethod = QStringLiteral("off");
        qInfo() << "glass backdrop: off";
    }
#else
    m_backdropMethod = QStringLiteral("unsupported");
#endif
}

void WindowController::scheduleGeometrySave()
{
    if (m_saveTimer)
        m_saveTimer->start();
}

void WindowController::saveGeometryNow()
{
    if (!m_window)
        return;
    QSettings s(m_settingsPath, QSettings::IniFormat);
    s.setValue(QStringLiteral("window/geometry"), m_window->geometry());
}
