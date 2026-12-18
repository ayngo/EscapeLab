#ifndef STARTSCENE_H
#define STARTSCENE_H

#include <QStringList>
#include <QWidget>

class QPushButton;
class QTimer;

/**
 * @brief 游戏开始界面。
 *
 * 展示标题、实验楼背景与主菜单（开始游戏 / 操作说明 / 退出）。
 * 点击开始游戏后发出 startGame()，由 GameManager 切入初始地图。
 */
class StartScene : public QWidget
{
    Q_OBJECT

public:
    explicit StartScene(QWidget *parent = nullptr);

signals:
    void startGame();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void showIntro();
    void showHelp();

private:
    void positionMenu();

    QPushButton *m_startBtn;
    QPushButton *m_helpBtn;
    QPushButton *m_exitBtn;

    // 底部轮播的小贴士：不动声色地把关键玩法先告诉玩家
    QStringList m_tips;
    QTimer *m_tipTimer;
    int m_tipIndex = 0;
};

#endif // STARTSCENE_H
