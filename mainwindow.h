#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QLabel>
#include <QPushButton>
#include <QDebug>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void initialize();
    void roll();
    void bet();
    void payout();
    void changeSymbolWeight();

    QString s1, s2, s3;
    int multiplier = 1;
    int n1, n2, n3, n4, n5, n6, n7, n8, n9, n10, n11, n12, n13, n14, n15, n16;
    int balanceValue = 100;
    int betValue = 5;
    int payoutValue = 0;
    int total = 0;
    const int wheelSize = 22;

signals:
    void stateChanged();

private slots:
    void onSpinClicked();
    void onSettingsClicked();
    void tickWheel1();
    void tickWheel2();
    void tickWheel3();
    void stopWheel1();
    void stopWheel2();
    void stopWheel3();

    void on_pushButton_clicked();

    void showPseudocode();
    void on_pushButton_2_clicked();

private:
    QStringList mainArray();
    QStringList wheel1();
    QStringList wheel2();
    QStringList wheel3();
    int weightForSymbol(const QString &symbol) const;
    int multiplierForWeight(int weight) const;
    double percentForWeight(int count) const;
    void updateWeightDisplays();
    void setupSlotUi();
    void finishSpin();

    Ui::MainWindow *ui;

    // Slot machine UI controls
    QWidget *m_slotWindow = nullptr;
    QLabel *m_w1TopLabel = nullptr;
    QLabel *m_w1MidLabel = nullptr;
    QLabel *m_w1BotLabel = nullptr;

    QLabel *m_w2TopLabel = nullptr;
    QLabel *m_w2MidLabel = nullptr;
    QLabel *m_w2BotLabel = nullptr;

    QLabel *m_w3TopLabel = nullptr;
    QLabel *m_w3MidLabel = nullptr;
    QLabel *m_w3BotLabel = nullptr;
    QLabel *m_balanceLabel = nullptr;
    QLabel *m_payoutLabel = nullptr;
    QPushButton *m_spinButton = nullptr;
    QPushButton *m_settingsButton = nullptr;

    // Reel data & animation state
    QStringList m_currentWheel1;
    QStringList m_currentWheel2;
    QStringList m_currentWheel3;
    int m_index1 = 0;
    int m_index2 = 0;
    int m_index3 = 0;
    int m_targetIndex1 = 0;
    int m_targetIndex2 = 0;
    int m_targetIndex3 = 0;
    bool m_spinning1 = false;
    bool m_spinning2 = false;
    bool m_spinning3 = false;

    QTimer *m_tickTimer1 = nullptr;
    QTimer *m_tickTimer2 = nullptr;
    QTimer *m_tickTimer3 = nullptr;
    void refreshWheelLabels(const QStringList &wheel, int centerIndex,
                            QLabel *topLabel, QLabel *midLabel, QLabel *botLabel);
};

#endif // MAINWINDOW_H