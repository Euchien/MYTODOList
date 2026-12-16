#include "TrayController.h"

#include <QAction>
#include <QBrush>
#include <QDebug>
#include <QIcon>
#include <QLinearGradient>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QSystemTrayIcon>

namespace {

QIcon makeTrayIcon()
{
    QPixmap pm(64, 64);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    QLinearGradient g(0, 0, 64, 64);
    g.setColorAt(0.0, QColor(QStringLiteral("#0A84FF")));
    g.setColorAt(1.0, QColor(QStringLiteral("#005FB8")));
    p.setBrush(QBrush(g));
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(QRectF(4, 4, 56, 56), 14, 14);
    QPen pen(Qt::white);
    pen.setWidthF(6);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    QPainterPath path;
    path.moveTo(18, 33);
    path.lineTo(28, 43);
    path.lineTo(47, 22);
    p.drawPath(path);
    p.end();
    return QIcon(pm);
}

} // namespace

TrayController::TrayController(QObject *parent)
    : QObject(parent)
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        qWarning() << "system tray not available";
        return;
    }

    m_menu = new QMenu();
    m_toggleAction = m_menu->addAction(QStringLiteral("显示/隐藏待办"));
    m_menu->addSeparator();
    m_quitAction = m_menu->addAction(QStringLiteral("退出"));
    connect(m_toggleAction, &QAction::triggered, this, &TrayController::toggleRequested);
    connect(m_quitAction, &QAction::triggered, this, &TrayController::quitRequested);

    m_tray = new QSystemTrayIcon(this);
    m_tray->setIcon(makeTrayIcon());
    m_tray->setToolTip(QStringLiteral("待办事项"));
    m_tray->setContextMenu(m_menu);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick)
            emit toggleRequested();
    });
    m_tray->show();
    qInfo() << "tray icon shown";
}

TrayController::~TrayController()
{
    delete m_menu;
    m_menu = nullptr;
}

bool TrayController::isAvailable() const
{
    return m_tray && m_tray->isVisible();
}
