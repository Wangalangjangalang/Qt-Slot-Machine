#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QRandomGenerator>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QSlider>
#include <cmath>
#include <QTextEdit>
#include <QFont>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    initialize();
    setupSlotUi();

    m_slotWindow->show();
    hide();
}

MainWindow::~MainWindow()
{
    delete m_slotWindow;
    delete ui;
}

void MainWindow::setupSlotUi()
{
    m_slotWindow = new QWidget;
    m_slotWindow->setWindowTitle(QStringLiteral("Slot Machine"));
    m_slotWindow->resize(540, 350);

    auto *mainLayout = new QVBoxLayout(m_slotWindow);

    auto *statusLayout = new QHBoxLayout;
    m_balanceLabel = new QLabel(QStringLiteral("Balance: %1$").arg(balanceValue), m_slotWindow);
    m_payoutLabel = new QLabel(QStringLiteral("Payout: %1$").arg(payoutValue), m_slotWindow);
    statusLayout->addWidget(m_balanceLabel);
    statusLayout->addWidget(m_payoutLabel);
    mainLayout->addLayout(statusLayout);

    auto *wheelsLayout = new QHBoxLayout;
    const QString outerStyle = QStringLiteral(
        "QLabel { font-size: 32px; padding: 6px 14px; background: #17171f; color: #8c8c9e; border-radius: 6px; }"
        );
    const QString midStyle = QStringLiteral(
        "QLabel { font-size: 44px; padding: 8px 14px; background: #262636; color: #ffffff;"
        " border: 2px solid #ffd166; border-radius: 6px; }"
        );

    auto makeWheelColumn = [&](QLabel *&topLbl, QLabel *&midLbl, QLabel *&botLbl,
                               const QString &tInit, const QString &mInit, const QString &bInit) {
        auto *col = new QVBoxLayout;
        col->setSpacing(4);

        topLbl = new QLabel(tInit, m_slotWindow);
        midLbl = new QLabel(mInit, m_slotWindow);
        botLbl = new QLabel(bInit, m_slotWindow);

        for (QLabel *lbl : {topLbl, botLbl}) {
            lbl->setAlignment(Qt::AlignCenter);
            lbl->setMinimumSize(105, 64);
            lbl->setStyleSheet(outerStyle);
        }

        midLbl->setAlignment(Qt::AlignCenter);
        midLbl->setMinimumSize(105, 78);
        midLbl->setStyleSheet(midStyle);

        col->addWidget(topLbl);
        col->addWidget(midLbl);
        col->addWidget(botLbl);
        wheelsLayout->addLayout(col);
    };

    makeWheelColumn(m_w1TopLabel, m_w1MidLabel, m_w1BotLabel,
                    QStringLiteral("🍋"), QStringLiteral("🍒"), QStringLiteral("🔔"));
    makeWheelColumn(m_w2TopLabel, m_w2MidLabel, m_w2BotLabel,
                    QStringLiteral("🍒"), QStringLiteral("🍋"), QStringLiteral("🍇"));
    makeWheelColumn(m_w3TopLabel, m_w3MidLabel, m_w3BotLabel,
                    QStringLiteral("💎"), QStringLiteral("🔔"), QStringLiteral("🍒"));

    mainLayout->addLayout(wheelsLayout);

    auto *buttonsLayout = new QHBoxLayout;
    m_spinButton = new QPushButton(QStringLiteral("Spin"), m_slotWindow);
    m_spinButton->setMinimumHeight(44);
    m_spinButton->setStyleSheet(
        QStringLiteral("QPushButton { background-color: #d62828; color: white; font-size: 16px; font-weight: bold; border-radius: 6px; }"
                       "QPushButton:disabled { background-color: #7a2e2e; }")
        );

    m_settingsButton = new QPushButton(QStringLiteral("Settings"), m_slotWindow);
    m_settingsButton->setMinimumHeight(44);

    buttonsLayout->addWidget(m_spinButton);
    buttonsLayout->addWidget(m_settingsButton);
    mainLayout->addLayout(buttonsLayout);

    m_tickTimer1 = new QTimer(this);
    m_tickTimer2 = new QTimer(this);
    m_tickTimer3 = new QTimer(this);
    m_tickTimer1->setInterval(50);
    m_tickTimer2->setInterval(50);
    m_tickTimer3->setInterval(50);

    connect(m_spinButton, &QPushButton::clicked, this, &MainWindow::onSpinClicked);
    connect(m_settingsButton, &QPushButton::clicked, this, &MainWindow::onSettingsClicked);

    connect(m_tickTimer1, &QTimer::timeout, this, &MainWindow::tickWheel1);
    connect(m_tickTimer2, &QTimer::timeout, this, &MainWindow::tickWheel2);
    connect(m_tickTimer3, &QTimer::timeout, this, &MainWindow::tickWheel3);

    const QList<QSlider *> sliders = {
        ui->verticalSlider, ui->verticalSlider_2, ui->verticalSlider_3, ui->verticalSlider_4,
        ui->verticalSlider_5, ui->verticalSlider_6, ui->verticalSlider_7, ui->verticalSlider_8,
        ui->verticalSlider_9, ui->verticalSlider_10, ui->verticalSlider_11, ui->verticalSlider_12,
        ui->verticalSlider_13, ui->verticalSlider_14, ui->verticalSlider_15, ui->verticalSlider_16
    };
    const QList<QSlider *> Hsliders = {
        ui->horizontalSlider
    };

    for (QSlider *slider : sliders) {
        if (slider) {
            slider->setRange(0, 10);
            connect(slider, &QSlider::valueChanged, this, &MainWindow::changeSymbolWeight);
        }
    }
    for (QSlider *Hslider : Hsliders) {
        if (Hslider) {
            Hslider->setRange(0, 100);
            connect(Hslider, &QSlider::valueChanged, this, &MainWindow::changeSymbolWeight);
        }
    }
}

void MainWindow::refreshWheelLabels(const QStringList &wheel, int centerIndex,
                                    QLabel *topLabel, QLabel *midLabel, QLabel *botLabel)
{
    if (!topLabel || !midLabel || !botLabel) {
        return;
    }

    if (wheel.isEmpty()) {
        topLabel->clear();
        midLabel->clear();
        botLabel->clear();
        return;
    }

    const int n = wheel.size();
    const int mid = ((centerIndex % n) + n) % n;
    const int top = (mid - 1 + n) % n;
    const int bot = (mid + 1) % n;

    topLabel->setText(wheel.at(top));
    midLabel->setText(wheel.at(mid));
    botLabel->setText(wheel.at(bot));
}

void MainWindow::onSpinClicked()
{
    if (m_spinning1 || m_spinning2 || m_spinning3) {
        return;
    }

    if (betValue <= 0 || balanceValue < betValue) {
        QMessageBox::warning(m_slotWindow, QStringLiteral("Spin"), QStringLiteral("Insufficient balance for bet."));
        return;
    }

    bet();
    roll();

    if (m_currentWheel1.isEmpty() || m_currentWheel2.isEmpty() || m_currentWheel3.isEmpty()) {
        return;
    }

    m_spinButton->setEnabled(false);
    m_spinning1 = true;
    m_spinning2 = true;
    m_spinning3 = true;

    m_tickTimer1->start();
    m_tickTimer2->start();
    m_tickTimer3->start();

    QTimer::singleShot(600, this, &MainWindow::stopWheel1);
    QTimer::singleShot(1050, this, &MainWindow::stopWheel2);
    QTimer::singleShot(1500, this, &MainWindow::stopWheel3);
}

void MainWindow::tickWheel1()
{
    if (m_currentWheel1.isEmpty()) return;
    m_index1 = (m_index1 + 1) % m_currentWheel1.size();
    refreshWheelLabels(m_currentWheel1, m_index1, m_w1TopLabel, m_w1MidLabel, m_w1BotLabel);
}

void MainWindow::tickWheel2()
{
    if (m_currentWheel2.isEmpty()) return;
    m_index2 = (m_index2 + 1) % m_currentWheel2.size();
    refreshWheelLabels(m_currentWheel2, m_index2, m_w2TopLabel, m_w2MidLabel, m_w2BotLabel);
}

void MainWindow::tickWheel3()
{
    if (m_currentWheel3.isEmpty()) return;
    m_index3 = (m_index3 + 1) % m_currentWheel3.size();
    refreshWheelLabels(m_currentWheel3, m_index3, m_w3TopLabel, m_w3MidLabel, m_w3BotLabel);
}

void MainWindow::stopWheel1()
{
    m_tickTimer1->stop();
    m_spinning1 = false;
    if (!m_currentWheel1.isEmpty()) {
        m_index1 = m_targetIndex1;
        refreshWheelLabels(m_currentWheel1, m_index1, m_w1TopLabel, m_w1MidLabel, m_w1BotLabel);
    }
    finishSpin();
}

void MainWindow::stopWheel2()
{
    m_tickTimer2->stop();
    m_spinning2 = false;
    if (!m_currentWheel2.isEmpty()) {
        m_index2 = m_targetIndex2;
        refreshWheelLabels(m_currentWheel2, m_index2, m_w2TopLabel, m_w2MidLabel, m_w2BotLabel);
    }
    finishSpin();
}

void MainWindow::stopWheel3()
{
    m_tickTimer3->stop();
    m_spinning3 = false;
    if (!m_currentWheel3.isEmpty()) {
        m_index3 = m_targetIndex3;
        refreshWheelLabels(m_currentWheel3, m_index3, m_w3TopLabel, m_w3MidLabel, m_w3BotLabel);
    }
    finishSpin();
}

void MainWindow::finishSpin()
{
    if (m_spinning1 || m_spinning2 || m_spinning3) {
        return;
    }

    payout();
    m_balanceLabel->setText(QStringLiteral("Balance: %1$").arg(balanceValue));
    m_payoutLabel->setText(QStringLiteral("Payout: %1$").arg(payoutValue));
    m_spinButton->setEnabled(true);
}

void MainWindow::onSettingsClicked()
{
    QDialog passDialog(m_slotWindow);
    passDialog.setWindowTitle(QStringLiteral("Enter Password"));

    auto *layout = new QVBoxLayout(&passDialog);
    auto *prompt = new QLabel(QStringLiteral("Enter password to open Developer Console:"), &passDialog);
    auto *input = new QLineEdit(&passDialog);
    input->setEchoMode(QLineEdit::Password);

    auto *okBtn = new QPushButton(QStringLiteral("Unlock"), &passDialog);
    layout->addWidget(prompt);
    layout->addWidget(input);
    layout->addWidget(okBtn);

    connect(okBtn, &QPushButton::clicked, &passDialog, &QDialog::accept);
    connect(input, &QLineEdit::returnPressed, &passDialog, &QDialog::accept);

    if (passDialog.exec() == QDialog::Accepted) {
        if (input->text() == QStringLiteral("password")) {
            passDialog.close();
            show();
            raise();
            activateWindow();
        } else {
            QMessageBox::warning(m_slotWindow, QStringLiteral("Access Denied"), QStringLiteral("Incorrect password."));
        }
    }
}

// main array (pool) ---------------------------------------------------------------------------------------------------------------------------------------------------

QStringList MainWindow::mainArray()
{
    struct SymbolWeight {
        int count;
        QString emoji;
    };

    const QList<SymbolWeight> weights = {
        { n1,  QStringLiteral("🍒") },   // 9
        { n2,  QStringLiteral("🍓") },   // 9
        { n3,  QStringLiteral("🔔") },   // 9
        { n4,  QStringLiteral("🌿") },   // 9
        { n5,  QStringLiteral("🍋") },   // 9
        { n6,  QStringLiteral("🪙") },   // 6
        { n7,  QStringLiteral("🍸") },   // 6
        { n8,  QStringLiteral("🍎") },   // 6
        { n9,  QStringLiteral("❤️") },   // 6
        { n10, QStringLiteral("🍇") },   // 3
        { n11, QStringLiteral("💎") },   // 3
        { n12, QStringLiteral("🍊") },   // 3
        { n13, QStringLiteral("💰") },   // 3
        { n14, QStringLiteral("7️⃣") },  // 3
        { n15, QStringLiteral("❓") },   // 1
        { n16, QStringLiteral("🍉") }    // 1
    };

    total = 0;
    for (const SymbolWeight &item : weights) {
        if (item.count > 0) {
            total += item.count;
        }
    }

    QStringList symbols;
    symbols.reserve(total);

    for (const SymbolWeight &item : weights) {
        for (int i = 0; i < item.count; ++i) {
            symbols.append(item.emoji);
        }
    }

    return symbols;
}

// wheels ---------------------------------------------------------------------------------------------------------------------------------------------------------------

QStringList MainWindow::wheel1()
{
    const QStringList pool = mainArray();
    QStringList wheel;

    if (pool.isEmpty() || wheelSize <= 0) {
        return wheel;
    }

    wheel.reserve(wheelSize);
    QRandomGenerator *rng = QRandomGenerator::global();

    for (int i = 0; i < wheelSize; ++i) {
        int randomIndex = rng->bounded(pool.size());
        wheel.append(pool.at(randomIndex));
    }

    return wheel;
}

QStringList MainWindow::wheel2()
{
    const QStringList pool = mainArray();
    QStringList wheel;

    if (pool.isEmpty() || wheelSize <= 0) {
        return wheel;
    }

    wheel.reserve(wheelSize);
    QRandomGenerator *rng = QRandomGenerator::global();

    for (int i = 0; i < wheelSize; ++i) {
        int randomIndex = rng->bounded(pool.size());
        wheel.append(pool.at(randomIndex));
    }

    return wheel;
}

QStringList MainWindow::wheel3()
{
    const QStringList pool = mainArray();
    QStringList wheel;

    if (pool.isEmpty() || wheelSize <= 0) {
        return wheel;
    }

    wheel.reserve(wheelSize);
    QRandomGenerator *rng = QRandomGenerator::global();

    for (int i = 0; i < wheelSize; ++i) {
        int randomIndex = rng->bounded(pool.size());
        wheel.append(pool.at(randomIndex));
    }

    return wheel;
}

// developer console and mechanism---------------------------------------------------------------------------------------------------------------------------------------

double MainWindow::percentForWeight(int count) const
{
    if (total <= 0 || count <= 0) {
        return 0.0;
    }
    const double exact = (static_cast<double>(count) * 100.0) / static_cast<double>(total);
    return std::round(exact * 10.0) / 10.0;
}

void MainWindow::updateWeightDisplays()
{
    ui->lcdNumber->display(percentForWeight(n1));
    ui->lcdNumber_2->display(percentForWeight(n2));
    ui->lcdNumber_3->display(percentForWeight(n3));
    ui->lcdNumber_4->display(percentForWeight(n4));
    ui->lcdNumber_5->display(percentForWeight(n5));
    ui->lcdNumber_6->display(percentForWeight(n6));
    ui->lcdNumber_7->display(percentForWeight(n7));
    ui->lcdNumber_8->display(percentForWeight(n8));
    ui->lcdNumber_9->display(percentForWeight(n9));
    ui->lcdNumber_10->display(percentForWeight(n10));
    ui->lcdNumber_11->display(percentForWeight(n11));
    ui->lcdNumber_12->display(percentForWeight(n12));
    ui->lcdNumber_13->display(percentForWeight(n13));
    ui->lcdNumber_14->display(percentForWeight(n14));
    ui->lcdNumber_15->display(percentForWeight(n15));
    ui->lcdNumber_16->display(percentForWeight(n16));

    ui->lcdNumber_17->display(percentForWeight(n1)*percentForWeight(n1)*percentForWeight(n1)/10000);
    ui->lcdNumber_18->display(percentForWeight(n2)*percentForWeight(n2)*percentForWeight(n2)/10000);
    ui->lcdNumber_19->display(percentForWeight(n3)*percentForWeight(n3)*percentForWeight(n3)/10000);
    ui->lcdNumber_20->display(percentForWeight(n4)*percentForWeight(n4)*percentForWeight(n4)/10000);
    ui->lcdNumber_21->display(percentForWeight(n5)*percentForWeight(n5)*percentForWeight(n5)/10000);
    ui->lcdNumber_22->display(percentForWeight(n5)*percentForWeight(n6)*percentForWeight(n6)/10000);
    ui->lcdNumber_23->display(percentForWeight(n7)*percentForWeight(n7)*percentForWeight(n7)/10000);
    ui->lcdNumber_24->display(percentForWeight(n8)*percentForWeight(n8)*percentForWeight(n8)/10000);
    ui->lcdNumber_25->display(percentForWeight(n9)*percentForWeight(n9)*percentForWeight(n9)/10000);
    ui->lcdNumber_26->display(percentForWeight(n10)*percentForWeight(n10)*percentForWeight(n10)/10000);
    ui->lcdNumber_27->display(percentForWeight(n11)*percentForWeight(n11)*percentForWeight(n11)/10000);
    ui->lcdNumber_28->display(percentForWeight(n12)*percentForWeight(n12)*percentForWeight(n12)/10000);
    ui->lcdNumber_29->display(percentForWeight(n13)*percentForWeight(n13)*percentForWeight(n13)/10000);
    ui->lcdNumber_30->display(percentForWeight(n14)*percentForWeight(n14)*percentForWeight(n14)/10000);
    ui->lcdNumber_31->display(percentForWeight(n15)*percentForWeight(n15)*percentForWeight(n15)/10000);
    ui->lcdNumber_32->display(percentForWeight(n16)*percentForWeight(n16)*percentForWeight(n16)/10000);

    ui->lcdNumber_33->display(betValue);
}

void MainWindow::initialize()
{
    n1 = 9;
    n2 = 9;
    n3 = 9;
    n4 = 9;
    n5 = 9;
    n6 = 6;
    n7 = 6;
    n8 = 6;
    n9 = 6;
    n10 = 3;
    n11 = 3;
    n12 = 3;
    n13 = 3;
    n14 = 3;
    n15 = 1;
    n16 = 1;

    ui->verticalSlider->setValue(9);
    ui->verticalSlider_2->setValue(9);
    ui->verticalSlider_3->setValue(9);
    ui->verticalSlider_4->setValue(9);
    ui->verticalSlider_5->setValue(9);
    ui->verticalSlider_6->setValue(6);
    ui->verticalSlider_7->setValue(6);
    ui->verticalSlider_8->setValue(6);
    ui->verticalSlider_9->setValue(6);
    ui->verticalSlider_10->setValue(3);
    ui->verticalSlider_11->setValue(3);
    ui->verticalSlider_12->setValue(3);
    ui->verticalSlider_13->setValue(3);
    ui->verticalSlider_14->setValue(3);
    ui->verticalSlider_15->setValue(1);
    ui->verticalSlider_16->setValue(1);

    ui->horizontalSlider->setValue(5);

    balanceValue = 100;
    betValue = 5;
    payoutValue = 0;
    multiplier = 1;

    mainArray();
    updateWeightDisplays();
}

void MainWindow::changeSymbolWeight()
{
    n1 = ui->verticalSlider->value();
    n2 = ui->verticalSlider_2->value();
    n3 = ui->verticalSlider_3->value();
    n4 = ui->verticalSlider_4->value();
    n5 = ui->verticalSlider_5->value();
    n6 = ui->verticalSlider_6->value();
    n7 = ui->verticalSlider_7->value();
    n8 = ui->verticalSlider_8->value();
    n9 = ui->verticalSlider_9->value();
    n10 = ui->verticalSlider_10->value();
    n11 = ui->verticalSlider_11->value();
    n12 = ui->verticalSlider_12->value();
    n13 = ui->verticalSlider_13->value();
    n14 = ui->verticalSlider_14->value();
    n15 = ui->verticalSlider_15->value();
    n16 = ui->verticalSlider_16->value();

    betValue = ui->horizontalSlider->value();

    mainArray();
    updateWeightDisplays();
}

void MainWindow::bet()
{
    balanceValue = balanceValue - betValue;
    m_balanceLabel->setText(QStringLiteral("Balance: %1$").arg(balanceValue));
}

int MainWindow::weightForSymbol(const QString &symbol) const
{
    if (symbol == QStringLiteral("🍒")) return n1;
    if (symbol == QStringLiteral("🍓")) return n2;
    if (symbol == QStringLiteral("🔔")) return n3;
    if (symbol == QStringLiteral("🌿")) return n4;
    if (symbol == QStringLiteral("🍋")) return n5;
    if (symbol == QStringLiteral("🪙")) return n6;
    if (symbol == QStringLiteral("🍸")) return n7;
    if (symbol == QStringLiteral("🍎")) return n8;
    if (symbol == QStringLiteral("❤️")) return n9;
    if (symbol == QStringLiteral("🍇")) return n10;
    if (symbol == QStringLiteral("💎")) return n11;
    if (symbol == QStringLiteral("🍊")) return n12;
    if (symbol == QStringLiteral("💰")) return n13;
    if (symbol == QStringLiteral("7️⃣")) return n14;
    if (symbol == QStringLiteral("❓")) return n15;
    if (symbol == QStringLiteral("🍉")) return n16;
    return 1;
}

int MainWindow::multiplierForWeight(int weight) const
{
    if (weight <= 0) {
        return 1;
    }
    return (10 + weight - 1) / weight;
}

void MainWindow::roll()
{
    changeSymbolWeight();

    m_currentWheel1 = wheel1();
    m_currentWheel2 = wheel2();
    m_currentWheel3 = wheel3();

    if (m_currentWheel1.isEmpty() || m_currentWheel2.isEmpty() || m_currentWheel3.isEmpty()) {
        s1.clear();
        s2.clear();
        s3.clear();
        multiplier = 1;
        emit stateChanged();
        return;
    }

    QRandomGenerator *rng = QRandomGenerator::global();
    m_targetIndex1 = rng->bounded(m_currentWheel1.size());
    m_targetIndex2 = rng->bounded(m_currentWheel2.size());
    m_targetIndex3 = rng->bounded(m_currentWheel3.size());

    s1 = m_currentWheel1.at(m_targetIndex1);
    s2 = m_currentWheel2.at(m_targetIndex2);
    s3 = m_currentWheel3.at(m_targetIndex3);

    QString matchedSymbol;
    if (s1 == s2 && s2 == s3) {
        matchedSymbol = s1;
    } else if (s1 == s2 || s1 == s3) {
        matchedSymbol = s1;
    } else if (s2 == s3) {
        matchedSymbol = s2;
    }

    multiplier = matchedSymbol.isEmpty()
                     ? 1
                     : multiplierForWeight(weightForSymbol(matchedSymbol));

    emit stateChanged();
}

void MainWindow::payout()
{
    if (!s1.isEmpty() && s1 == s2 && s2 == s3) {
        payoutValue = 100 * multiplier;
    } else if (!s1.isEmpty() && (s1 == s2 || s1 == s3 || (!s2.isEmpty() && s2 == s3))) {
        payoutValue = 15 * multiplier;
    } else {
        payoutValue = 0;
    }

    balanceValue += payoutValue;
    emit stateChanged();
}

void MainWindow::on_pushButton_clicked()
{
    n1 = 9;
    n2 = 9;
    n3 = 9;
    n4 = 9;
    n5 = 9;
    n6 = 6;
    n7 = 6;
    n8 = 6;
    n9 = 6;
    n10 = 3;
    n11 = 3;
    n12 = 3;
    n13 = 3;
    n14 = 3;
    n15 = 1;
    n16 = 1;

    ui->verticalSlider->setValue(9);
    ui->verticalSlider_2->setValue(9);
    ui->verticalSlider_3->setValue(9);
    ui->verticalSlider_4->setValue(9);
    ui->verticalSlider_5->setValue(9);
    ui->verticalSlider_6->setValue(6);
    ui->verticalSlider_7->setValue(6);
    ui->verticalSlider_8->setValue(6);
    ui->verticalSlider_9->setValue(6);
    ui->verticalSlider_10->setValue(3);
    ui->verticalSlider_11->setValue(3);
    ui->verticalSlider_12->setValue(3);
    ui->verticalSlider_13->setValue(3);
    ui->verticalSlider_14->setValue(3);
    ui->verticalSlider_15->setValue(1);
    ui->verticalSlider_16->setValue(1);

    ui->horizontalSlider->setValue(5);

    betValue = 5;

    mainArray();
    updateWeightDisplays();
}
void MainWindow::showPseudocode()
{

    auto *dialog = new QDialog(this);
    dialog->setWindowTitle(QStringLiteral("Slot Machine Pseudocode"));
    dialog->resize(520, 460);
    dialog->setAttribute(Qt::WA_DeleteOnClose);

    auto *layout = new QVBoxLayout(dialog);

    auto *textArea = new QTextEdit(dialog);
    textArea->setReadOnly(true);
    textArea->setFont(QFont(QStringLiteral("Courier New"), 10));
    textArea->setPlainText(R"(
STATE

INTEGER n1, n2 n3, n4, n5, n6, n7, n8, n9, n10, n11, n12, n13, n14, n15, n16
INTEGER balanceValue
INTEGER betValue
INTEGER payoutValue
INTEGER multiplier
constant INTEGER wheelSize = 22
VECTOR mainArray()
VECTOR wheel1()
VECTOR wheel2()
VECTOR wheel3()
m_tickTimer1 → interval = 50 milliseconds
m_tickTimer2 → interval = 50 milliseconds
m_tickTimer3 → interval = 50 milliseconds

CONNECT m_tickTimer1 to tickWheel1()
CONNECT m_tickTimer2 to tickWheel2()
CONNECT m_tickTimer3 to tickWheel3()



ON STARTUP
initialize()

FUNCTION initialize()
n1 = 9
n2 = 9
n3 = 9
n4 = 9
n5 = 9
n6 = 6
n7 = 6
n8 = 6
n9 = 6
n10 = 3
n11 = 3
n12 = 3
n13 = 3
n14 = 3
n15 = 1
n16 = 1

SET MainWindow verticalSlider value TO 9
SET MainWindow verticalSlider_2 value TO 9
SET MainWindow verticalSlider_3 value TO 9
SET MainWindow verticalSlider_4 value TO 9
SET MainWindow verticalSlider_5 value TO 9
SET MainWindow verticalSlider_6 value TO 6
SET MainWindow verticalSlider_7 value TO 6
SET MainWindow verticalSlider_8 value TO 6
SET MainWindow verticalSlider_9 value TO 6
SET MainWindow verticalSlider_10 value TO 3
SET MainWindow verticalSlider_11 value TO 3
SET MainWindow verticalSlider_12 value TO 3
SET MainWindow verticalSlider_13 value TO 3
SET MainWindow verticalSlider_14 value TO 3
SET MainWindow verticalSlider_15 value TO 1
SET MainWindow verticalSlider_16 value TO 1

balanceValue = 100
betValue = 5
payoutValue = 0
multiplier = 1

SETUP VECTOR mainArray()
updateWeightDisplays()



VECTOR mainArray()
CONSISTS OF ELEMENTS:
{🍒, FREQUENCY IN ARRAY = n1}
{🍓, FREQUENCY IN ARRAY = n2}
{🔔, FREQUENCY IN ARRAY = n3}
{🌿, FREQUENCY IN ARRAY = n4}
{🍋, FREQUENCY IN ARRAY = n5}
{🪙, FREQUENCY IN ARRAY = n6}
{🍸, FREQUENCY IN ARRAY = n7}
{🍎, FREQUENCY IN ARRAY = n8}
{❤️, FREQUENCY IN ARRAY = n9}
{🍇, FREQUENCY IN ARRAY = n10}
{💎, FREQUENCY IN ARRAY = n11}
{🍊, FREQUENCY IN ARRAY = n12}
{💰, FREQUENCY IN ARRAY = n13}
{7️⃣, FREQUENCY IN ARRAY = n14}
{❓️, FREQUENCY IN ARRAY = n15}
{🍉, FREQUENCY IN ARRAY = n16}


//Creates a pool consisting of elements: 🍒, 🍓, 🔔, 🌿, 🍋, 🪙, 🍸, 🍎, ❤️, 🍇, 💎, 🍊, 💰, 7️⃣, ❓️, and 🍉; with frequencies n1, n2, n3,..., and n16 respectively


VECTOR wheel1()

NUMBER OF ELEMENTS = wheelSize

pool = mainArray()

IF (pool is empty OR wheelSize<=0),
THEN RETURN wheel

FOR (INTEGER i = 0, and i < wheelSize; INCREMENT i)
ADD RANDOM Element from pool to wheel1()
RETURN wheel

//Sets the mainArray() as the pool to take elements from, and wheel1() takes random elements from the pool until it is full (when there are already 22/wheelSize number of elements).


VECTOR wheel2()

NUMBER OF ELEMENTS = wheelSize

pool = mainArray()

IF (pool is empty OR wheelSize<=0), THEN RETURN wheel

FOR (INTEGER i = 0, and i < wheelSize; increment i)
ADD RANDOM Element from pool to wheel2()
RETURN wheel



VECTOR wheel3()

NUMBER OF ELEMENTS = wheelSize

pool = mainArray()

IF (pool is empty OR wheelSize<=0), THEN RETURN wheel

FOR (INTEGER i = 0, and i < wheelSize; increment i)
ADD RANDOM Element from pool to wheel3()
RETURN wheel




FUNCTION roll()
    changeSymbolWeight()
IF wheel1() is empty OR wheel2() is empty OR wheel3() is empty
CLEAR s1
CLEAR s2
CLEAR s3
                multiplier = 1
                RETURN



s1 = RANDOM symbol from wheel1()
s2 = RANDOM symbol from wheel2()
s3 = RANDOM symbol from wheel3()

IF s1 is EQUIVALENT to s2 AND s2is EQUIVALENT to s3
        MATCHING Symbols = s1

ELSE IF s1 is EQUIVALENT to s2 OR s1 is EQUIVALENT to s3
        MATCHING Symbols = s1

ELSE IF s2 is EQUIVALENT to s3
        MATCHING Symbols = s2

IF there are no MATCHING Symbols
THEN multiplier is 1
ELSE multiplier = multiplier for frequency of MATCHING Symbols
//Multiplier formula ^

//Picks random elements from wheel1(), wheel2(), and wheel3() and selects them to be s1, s2, and s3 respectively. If s1, s2, and s3 are the same symbol, the program will use the weight of s1 in the multiplier formula. If s1, s2, and s3 do not all match but s1 matches with either s2 or s3, then the program will use the weight of s1 for the multiplier formula, and if s1 doesn’t match with anything, but s2 matches with s3, then the program will use the weight of s2 in the multiplier formula. However, if none of the symbols matches, then the multiplier will equal 1.

multiplier for frequency of MATCHING Symbols = (10 + FREQUENCY IN ARRAY of MATCHING Symbols - 1)/FREQUENCY IN ARRAY of MATCHING Symbols

//FREQUENCY IN ARRAY = weight




FUNCTION bet()
balanceValue = balanceValue - betValue

FUNCTION payout()

IF s1 is not empty AND s1 is EQUIVALENT to s2 AND s2 is EQUIVALENT to s3
THEN payoutValue = 100 * multiplier

ELSE IF s1 is not empty AND (s1 is EQUIVALENT to s2 OR s1 is EQUIVALENT to s3 OR (s2 is NOT empty AND s2 is EQUIVALENT to s3))
THEN payoutValue = 15 * multiplier

ELSE payoutValue = 0

balanceValue = balanceValue + payoutValue

//Determines the payout at the end of the roll. If there are 3 matching symbols, then the payout is 100*multiplier of matching symbols. If there are 2 matching symbols, then the payout is 15*multiplier of matching symbols. However, if there are no matching symbols, the payout is zero.


FUNCTION onSpinClicked()
IF wheel1() is spinning OR wheel2() is spinning OR wheel3() is spinning,
THEN RETURN

IF balanceValue < betValue,
THEN RETURN
TRIGGER pop-up saying “Insufficient bet”

bet()
roll()

IF wheel1() is EMPTY OR wheel2() is EMPTY OR wheel3() is EMPTY
THEN RETURN

DISABLE Spin Button
SET wheel1() is spinning to TRUE
SET wheel2() is spinning to TRUE
SET wheel3() is spinning to TRUE

START m_tickTimer1
START m_tickTimer2
START m_tickTimer3

after 600 milliseconds, stopWheel1()
after 1050 milliseconds, stopWheel2()
after 1500 milliseconds, stopWheel3()

//Determines what happens when the “Spin” button is clicked. When wheel1(), wheel2(), or wheel3() is spinning, then the “Spin” button doesn't do anything upon clicking. The same happens when the user's balance is less than the betting price or when either wheels are empty. Otherwise, the wheels start spinning and timers are set for each wheel. When the wheels are spinning, they cycle through their respective vectors with the top, middle, and bottom rows displaying the symbols the wheels are cycling on. After the set time for each wheel, their respective timers are stopped according to their respective set times. After that, the stopWheel…() functions are activated which snap the current symbols to a predetermined set of symbols (s1, s2, s3 for the middle rows, the symbols before them for the top rows, and the symbols after them in the vectors for the bottom rows).



FUNCTION stopWheel1()
STOP m_tickTimer1
SET wheel1() is spinning to FALSE
IF (wheel1() is NOT empty)
SET middle row symbol to s1
SET top row symbol to symbol before s1
SET bottom row symbol to symbol after s1
finishSpin()



FUNCTION stopWheel2()
STOP m_tickTimer2
SET wheel2() is spinning to FALSE
IF (wheel2() is NOT empty)
SET middle row symbol to s2
SET top row symbol to symbol before s2
SET bottom row symbol to symbol after s2
finishSpin()



FUNCTION stopWheel3()
STOP m_tickTimer1
SET wheel3() is spinning to FALSE
IF (wheel3() is NOT empty)
SET middle row symbol to s3
SET top row symbol to symbol before s3
SET bottom row symbol to symbol after s3
finishSpin()

FUNCTION tickWheel1()
IF wheel1() is empty
THEN RETURN
CYCLE through wheel1() elements



FUNCTION tickWheel2()
IF wheel2() is empty
THEN RETURN
CYCLE through wheel2() elements




FUNCTION tickWheel3()
IF wheel3() is empty
THEN RETURN
CYCLE through wheel3() elements






FUNCTION updateWeightDisplays()
DISPLAY on MainWindow lcdNumber the value of (n1*100)/total
DISPLAY on MainWindow lcdNumber_2 the value of (n2*100)/total
DISPLAY on MainWindow lcdNumber_3 the value of (n3*100)/total
DISPLAY on MainWindow lcdNumber_4 the value of (n4*100)/total
DISPLAY on MainWindow lcdNumber _5 the value of (n5*100)/total
DISPLAY on MainWindow lcdNumber_6 the value of (n6*100)/total
DISPLAY on MainWindow lcdNumber_7 the value of (n7*100)/total
DISPLAY on MainWindow lcdNumber_8 the value of (n8*100)/total
DISPLAY on MainWindow lcdNumber_9 the value of (n9*100)/total
DISPLAY on MainWindow lcdNumber_10 the value of (n10*100)/total
DISPLAY on MainWindow lcdNumber_11 the value of (n11*100)/total
DISPLAY on MainWindow lcdNumber_12 the value of (n12*100)/total
DISPLAY on MainWindow lcdNumber_13 the value of (n13*100)/total
DISPLAY on MainWindow lcdNumber_14 the value of (n14*100)/total
DISPLAY on MainWindow lcdNumber_15 the value of (n15*100)/total
DISPLAY on MainWindow lcdNumber_16 the value of (n16*100)/total


DISPLAY on MainWindow lcdNumber_17 the value of ((n1*100)/total)*(n1*100)/total)*(n1*100)/total)/10000
DISPLAY on MainWindow lcdNumber_18 the value of ((n2*100)/total)*(n2*100)/total)*(n2*100)/total)/10000
DISPLAY on MainWindow lcdNumber_19 the value of ((n3*100)/total)*(n3*100)/total)*(n3*100)/total)/10000
DISPLAY on MainWindow lcdNumber_20 the value of ((n4*100)/total)*(n4*100)/total)*(n4*100)/total)/10000
DISPLAY on MainWindow lcdNumber_21 the value of ((n5*100)/total)*(n5*100)/total)*(n5*100)/total)/10000
DISPLAY on MainWindow lcdNumber_22 the value of ((n6*100)/total)*(n6*100)/total)*(n6*100)/total)/10000
DISPLAY on MainWindow lcdNumber_23 the value of ((n7*100)/total)*(n7*100)/total)*(n7*100)/total)/10000
DISPLAY on MainWindow lcdNumber_24 the value of ((n8*100)/total)*(n8*100)/total)*(n8*100)/total)/10000
DISPLAY on MainWindow lcdNumber_25 the value of ((n9*100)/total)*(n9*100)/total)*(n9*100)/total)/10000
DISPLAY on MainWindow lcdNumber_26 the value of ((n10*100)/total)*(n10*100)/total)*(n10*100)/total)/10000
DISPLAY on MainWindow lcdNumber_27 the value of ((n11*100)/total)*(n11*100)/total)*(n11*100)/total)/10000
DISPLAY on MainWindow lcdNumber_28 the value of ((n12*100)/total)*(n12*100)/total)*(n12*100)/total)/10000
DISPLAY on MainWindow lcdNumber_29 the value of ((n13*100)/total)*(n13*100)/total)*(n13*100)/total)/10000
DISPLAY on MainWindow lcdNumber_30 the value of ((n14*100)/total)*(n14*100)/total)*(n14*100)/total)/10000
DISPLAY on MainWindow lcdNumber_31 the value of ((n15*100)/total)*(n15*100)/total)*(n15*100)/total)/10000
DISPLAY on MainWindow lcdNumber_32 the value of ((n16*100)/total)*(n16*100)/total)*(n16*100)/total)/10000

DISPLAY on MainWindow lcdNumber_33 the value of betValue


//Displays the probability of getting each symbol, jackpot from each symbol, and the betting price upon rolling on the LCDs under the sliders in the MainWindow ui

FUNCTION changeSymbolWeights()
n1 = MainWindow verticalSlider value
n2 = MainWindow verticalSlider_2 value
n3 = MainWindow verticalSlider_3 value
n4 = MainWindow verticalSlider_4 value
n5 = MainWindow verticalSlider_5 value
n6 = MainWindow verticalSlider_6 value
n7 = MainWindow verticalSlider_7 value
n8 = MainWindow verticalSlider_8 value
n9 = MainWindow verticalSlider_9 value
n10 = MainWindow verticalSlider_10 value
n11 = MainWindow verticalSlider_11 value
n12 = MainWindow verticalSlider_12 value
n13 = MainWindow verticalSlider_13 value
n14 = MainWindow verticalSlider_14 value
n15 = MainWindow verticalSlider_15 value
n16 = MainWindow verticalSlider_16 value

betValue = MainWindow horizontalSlider value

SETUP VECTOR mainArray()
updateWeightDisplays()

//Enables the user to change the weight of each symbol and the betting price using sliders


FUNCTION onSettingsClicked()
OPEN Dialog to enter password
IF entered password = “password”
THEN show MainWindow ui

FUNCTION finishSpin()
IF wheel1() is spinning OR wheel2() is spinning OR wheel3() is spinning
THEN RETURN
payout()



/*This code was made with the help of Google Gemini
The following are the prompts used to aid this project:


(code) "im trying to make a working slot machine in qt using c++ and im trying to populate the vector mainArray() with n1 number of the cherry emoji symbol. how do i do that and where do i put the new code"


"these are the symbols i want to use
🍒, 🍓, 🔔, 🌿, 🍋, 🪙, 🍸, 🍎, ❤️, 🍇, 💎, 🍊, 💰, 7️⃣, ❓️, 🍉"


"how do i populate the vector wheel1() with randomly-picked elements from mainArray() using QRandomGenerate"


"how do you create a roll() function that gives you a large payout of 100 multiplied by a multiplier depending on the symbols you jackpotted (rarer symbols have higher multipliers) if you jackpotted, and a smaller payout of 15 multiplied by the same multiplier if you get two matching symbols, with no matching symbols yielding nothing"


"undeclared use of m_balanceValue"


"there are several errors in this code below (code) "


"could you code the ui for this using QPushButton and QTimer, creating three wheels (each wheel displays wheel1(), wheel2(), and wheel3() respectively). There are two buttons: the Spin button (which activates roll() and payout()) --when roll is activated, all wheels start spinning at the same time, with wheel1() stopping after 0.6 seconds, wheel2() stopping after 1.05s, and wheel3() stopping after 1.5s; and the settings button, which when pressed, a window pops up, prompting the user to enter the password "password", in which when "password" is entered, the window password entering window will close and the mainwindow.ui window with all the vertical sliders to change the frequency of each symbol will appear""


"no member named timeout in qpushbutton"


"(code) " --- this is to check for errors


"(code)
why doesnt my lcd displays display anything"


"could you show me what the full codes in each file looks like"


"(code) some lcds display 0 despite their respective sliders being well above zero"


"why are the question mark and watermelon percentages always higher than the other symbol percentages when all the sliders are set to maximum"


"(code) sometimes the lcds dont display the correct percentages (as in sometimes, when the slider value is set to 0, the lcd output is more than 0) "


"could you perhaps tweak the ui a bit so that it displays three wheels that display 3 symbols each with the middle symbols at the end of the spinning being the symbols that determine the payout"


"what does the full mainwindow.cpp code look like with all the aforementioned changes"


"why doesn't pressing the pseudocode button do anything
(code) "


"why doesnt it do anything if it is only connected to on_pushButton_2_clicked(0"


"where to put dialog->exec();"

*/

)");

    layout->addWidget(textArea);
    dialog->show();
}
void MainWindow::on_pushButton_2_clicked()
{
    showPseudocode();
}

