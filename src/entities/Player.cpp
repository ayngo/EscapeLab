#include "entities/Player.h"

#include "core/TileArt.h"

#include <QPainter>
#include <QtMath>

namespace {
constexpr int SpriteWidth = 56;
constexpr int SpriteHeight = 60;
}

Player::Player(int tileSize, QGraphicsItem *parent)
    : QGraphicsObject(parent),
      m_tileSize(tileSize)
{
    setSprite(QPixmap(QStringLiteral(":/assets/characters/player_female_front.png")));
    const QPixmap side(QStringLiteral(":/assets/characters/player_female_right.png"));
    if (!side.isNull())
        m_sideSprite = side.scaled(SpriteWidth, SpriteHeight,
                                   Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

void Player::setMovement(qreal vx, qreal vy)
{
    const int oldFacing = m_facing;
    const bool oldHorizontalPose = m_horizontalPose;
    m_vx = vx;
    m_vy = vy;
    if (vx > 0)
        m_facing = 1;
    else if (vx < 0)
        m_facing = -1;
    m_horizontalPose = vx != 0.0;
    if (oldFacing != m_facing || oldHorizontalPose != m_horizontalPose)
        update();
}

void Player::tick(qreal deltaSeconds, const QList<QRectF> &solids)
{
    const qreal stepX = m_vx * m_speed * deltaSeconds;
    const qreal stepY = m_vy * m_speed * deltaSeconds;

    if (m_vx != 0.0 || m_vy != 0.0) {
        m_walkPhase += deltaSeconds * 9.0;
        if (m_walkPhase > 1e6)
            m_walkPhase = 0.0;
        update();
    } else {
        if (m_walkPhase != 0.0)
            update();
        m_walkPhase = 0.0;
    }

    if (stepX != 0.0) {
        const qreal oldX = x();
        setPos(oldX + stepX, y());
        if (collides(solids))
            setPos(oldX, y());
    }

    if (stepY != 0.0) {
        const qreal oldY = y();
        setPos(x(), oldY + stepY);
        if (collides(solids))
            setPos(x(), oldY);
    }
}

void Player::setSpeed(qreal pixelsPerSecond)
{
    m_speed = pixelsPerSecond;
}

qreal Player::speed() const
{
    return m_speed;
}

void Player::setSprite(const QPixmap &pixmap)
{
    m_sprite = pixmap.isNull() ? QPixmap()
                               : pixmap.scaled(SpriteWidth, SpriteHeight,
                                               Qt::KeepAspectRatio, Qt::SmoothTransformation);
    update();
}

QRectF Player::collisionRect() const
{
    // 只用脚边区域碰撞；角色立绘放大后仍能穿过原本的地图通道。
    return mapRectToScene(QRectF(16, 34, 24, 26));
}

QRectF Player::boundingRect() const
{
    return QRectF(0, 0, SpriteWidth, SpriteHeight);
}

bool Player::collides(const QList<QRectF> &solids) const
{
    const QRectF me = collisionRect();
    for (const QRectF &s : solids) {
        if (me.intersects(s))
            return true;
    }
    return false;
}

void Player::paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
                   QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    const QRectF r = boundingRect();

    // 脚下投影，让角色在地板上"落地"
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, 72));
    painter->drawEllipse(QRectF(r.left() + 4, r.bottom() - 7, r.width() - 8, 7));

    const QPixmap pm = (m_horizontalPose && !m_sideSprite.isNull())
                           ? m_sideSprite
                           : (m_sprite.isNull() ? TileArt::get(TileArt::player()) : m_sprite);
    if (!pm.isNull()) {
        const qreal bob = m_walkPhase > 0.0 ? -qAbs(qSin(m_walkPhase)) : 0.0;
        const QRectF target((r.width() - pm.width()) / 2.0,
                            r.bottom() - pm.height() + bob,
                            pm.width(), pm.height());
        if (m_facing < 0) {
            painter->save();
            painter->translate(target.center());
            painter->scale(-1.0, 1.0);
            painter->translate(-target.center());
            painter->drawPixmap(target, pm, QRectF(pm.rect()));
            painter->restore();
        } else {
            painter->drawPixmap(target, pm, QRectF(pm.rect()));
        }
        return;
    }

    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(70, 110, 200));
    painter->drawRoundedRect(QRectF(r.left() + 3, r.top() + 12, 24, 20), 6, 6);

    painter->setBrush(QColor(245, 214, 184));
    painter->drawEllipse(QPointF(r.center().x(), r.top() + 8), 8, 8);

    painter->setBrush(QColor(40, 40, 50));
    const qreal eyeX = r.center().x() + m_facing * 2.5;
    painter->drawEllipse(QPointF(eyeX, r.top() + 7), 1.6, 1.6);
}
