#ifndef SIMPLEQTELEVATOR_H
#define SIMPLEQTELEVATOR_H

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTimer>
#include <QString>
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QColor>
#include <QRectF>
#include <vector>
#include <algorithm>
#include <cmath>
#include "ElevatorLogic.h"
#include "ElevatorStyles.h"

class ElevatorShaftWidget : public QWidget {
    Q_OBJECT

private:
    double visualFloor;
    int targetVisualFloor;
    int passengers;
    bool doorOpen;
    bool emergency;
    std::vector<int> queuedFloors;

public:
    explicit ElevatorShaftWidget(QWidget *parent = nullptr)
        : QWidget(parent),
          visualFloor(0.0),
          targetVisualFloor(0),
          passengers(0),
          doorOpen(false),
          emergency(false) {
        setMinimumWidth(210);
        setMinimumHeight(460);
    }

    void syncState(int currentFloor, int passengerCount, bool isDoorOpen, bool isEmergency, const std::vector<int> &queue) {
        targetVisualFloor = currentFloor;
        passengers = passengerCount;
        doorOpen = isDoorOpen;
        emergency = isEmergency;
        queuedFloors = queue;
    }

    void advanceAnimation() {
        double diff = static_cast<double>(targetVisualFloor) - visualFloor;
        if (std::abs(diff) < 0.015) {
            visualFloor = static_cast<double>(targetVisualFloor);
        } else {
            visualFloor += diff * 0.18;
        }
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const int topMargin = 20;
        const int bottomMargin = 20;
        const int totalFloors = ElevatorLogic::MAX_FLOOR - ElevatorLogic::MIN_FLOOR;
        const int shaftHeight = height() - topMargin - bottomMargin;
        const double floorStep = static_cast<double>(shaftHeight) / totalFloors;

        const int leftLabelWidth = 42;
        const int shaftX = leftLabelWidth + 10;
        const int shaftWidth = 96;

        auto floorToY = [&](double fl) -> double {
            return topMargin + (ElevatorLogic::MAX_FLOOR - fl) * floorStep;
        };

        painter.setPen(QPen(QColor("#94a3b8"), 2));
        painter.setBrush(QColor("#f8fafc"));
        painter.drawRoundedRect(shaftX, topMargin, shaftWidth, shaftHeight, 6, 6);

        QFont labelFont = painter.font();
        labelFont.setBold(true);
        labelFont.setPointSize(11);
        painter.setFont(labelFont);

        for (int f = ElevatorLogic::MAX_FLOOR; f >= ElevatorLogic::MIN_FLOOR; --f) {
            double y = floorToY(static_cast<double>(f));

            painter.setPen(QPen(QColor("#cbd5e1"), 1, Qt::DashLine));
            painter.drawLine(shaftX, static_cast<int>(y), shaftX + shaftWidth, static_cast<int>(y));

            bool inQueue = std::find(queuedFloors.begin(), queuedFloors.end(), f) != queuedFloors.end();
            painter.setPen(inQueue ? QColor("#d97706") : QColor("#334155"));
            painter.drawText(4, static_cast<int>(y) + 5, QString("H%1").arg(f));

            if (inQueue) {
                painter.setBrush(QColor("#f59e0b"));
                painter.setPen(Qt::NoPen);
                painter.drawEllipse(QPointF(shaftX + shaftWidth + 14, y), 5, 5);
            }
        }

        double cabHeight = std::max(28.0, floorStep * 0.85);
        double cabCenterY = floorToY(visualFloor);
        double cabY = cabCenterY - cabHeight / 2.0;
        double cabX = shaftX + 8;
        double cabWidth = shaftWidth - 16;

        QColor cabColor = emergency ? QColor("#dc2626")
                                    : (doorOpen ? QColor("#16a34a") : QColor("#2563eb"));

        painter.setPen(QPen(cabColor.darker(130), 2));
        painter.setBrush(cabColor);
        painter.drawRoundedRect(QRectF(cabX, cabY, cabWidth, cabHeight), 4, 4);

        double innerPad = 4.0;
        double doorAreaW = cabWidth - innerPad * 2;
        double doorAreaH = cabHeight - innerPad * 2;
        double gap = doorOpen ? doorAreaW * 0.55 : 1.0;
        double singleDoorW = std::max(2.0, (doorAreaW - gap) / 2.0);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#e2e8f0"));
        painter.drawRect(QRectF(cabX + innerPad, cabY + innerPad, singleDoorW, doorAreaH));
        painter.drawRect(QRectF(cabX + cabWidth - innerPad - singleDoorW, cabY + innerPad, singleDoorW, doorAreaH));

        painter.setPen(QColor("#0f172a"));
        QFont cabFont = painter.font();
        cabFont.setPointSize(10);
        cabFont.setBold(true);
        painter.setFont(cabFont);
        painter.drawText(QRectF(cabX, cabY, cabWidth, cabHeight), Qt::AlignCenter, QString("%1 մարդ").arg(passengers));
    }
};

class SimpleQtElevator : public QWidget {
    Q_OBJECT

private:
    ElevatorLogic logic;
    QTimer moveTimer;
    QTimer animTimer;
    QTimer idleTimer;

    ElevatorShaftWidget *shaftWidget;

    QLabel *floorLabel;
    QLabel *queueLabel;
    QLabel *statusLabel;
    QLabel *idleLabel;
    QLabel *weightLabel;
    QLabel *doorLabel;

    QPushButton *openBtn;
    QPushButton *closeBtn;
    QPushButton *stopBtn;

    std::vector<QPushButton *> insideFloorButtons;

public:
    explicit SimpleQtElevator(QWidget *parent = nullptr)
        : QWidget(parent),
          shaftWidget(new ElevatorShaftWidget(this)),
          floorLabel(new QLabel(this)),
          queueLabel(new QLabel(this)),
          statusLabel(new QLabel(this)),
          idleLabel(new QLabel(this)),
          weightLabel(new QLabel(this)),
          doorLabel(new QLabel(this)),
          openBtn(new QPushButton("Բաց պահել դռները", this)),
          closeBtn(new QPushButton("Արագ փակել դռները", this)),
          stopBtn(new QPushButton("STOP (Վթարային կանգառ)", this)) {

        setWindowTitle("Qt Վերելակ — 2D Մոդել");
        resize(780, 560);

        QHBoxLayout *mainLayout = new QHBoxLayout(this);

        QVBoxLayout *shaftLayout = new QVBoxLayout();
        QLabel *shaftTitle = new QLabel("<b>2D Շախտայի մոդել</b>", this);
        shaftTitle->setAlignment(Qt::AlignCenter);
        shaftLayout->addWidget(shaftTitle);
        shaftLayout->addWidget(shaftWidget);
        mainLayout->addLayout(shaftLayout);

        QVBoxLayout *centerLayout = new QVBoxLayout();

        floorLabel->setAlignment(Qt::AlignCenter);
        floorLabel->setStyleSheet(ElevatorStyles::floorLabelStyle());
        centerLayout->addWidget(floorLabel);

        queueLabel->setWordWrap(true);
        queueLabel->setStyleSheet(ElevatorStyles::queueLabelStyle());
        centerLayout->addWidget(queueLabel);

        statusLabel->setWordWrap(true);
        statusLabel->setStyleSheet(ElevatorStyles::normalTextStyle());
        centerLayout->addWidget(statusLabel);

        idleLabel->setWordWrap(true);
        idleLabel->setStyleSheet(ElevatorStyles::queueLabelStyle());
        centerLayout->addWidget(idleLabel);

        weightLabel->setAlignment(Qt::AlignCenter);
        centerLayout->addWidget(weightLabel);

        doorLabel->setAlignment(Qt::AlignCenter);
        centerLayout->addWidget(doorLabel);

        QHBoxLayout *doorButtonsLayout = new QHBoxLayout();
        openBtn->setStyleSheet(ElevatorStyles::doorButtonStyle());
        closeBtn->setStyleSheet(ElevatorStyles::doorButtonStyle());
        doorButtonsLayout->addWidget(openBtn);
        doorButtonsLayout->addWidget(closeBtn);
        centerLayout->addLayout(doorButtonsLayout);

        stopBtn->setStyleSheet(ElevatorStyles::stopButtonStyle());
        centerLayout->addWidget(stopBtn);

        centerLayout->addStretch();
        mainLayout->addLayout(centerLayout, 1);

        QHBoxLayout *floorsColumnsLayout = new QHBoxLayout();
        QVBoxLayout *outsideLayout = new QVBoxLayout();
        QVBoxLayout *insideLayout = new QVBoxLayout();

        outsideLayout->addWidget(new QLabel("<b>Դրսից կանչել</b>", this));
        insideLayout->addWidget(new QLabel("<b>Ներսից սեղմել</b>", this));

        for (int floor = ElevatorLogic::MAX_FLOOR; floor >= ElevatorLogic::MIN_FLOOR; --floor) {
            QPushButton *outBtn = new QPushButton(QString("Կանչել Հարկ %1").arg(floor), this);
            QPushButton *inBtn = new QPushButton(QString("Հարկ %1").arg(floor), this);

            outsideLayout->addWidget(outBtn);
            insideLayout->addWidget(inBtn);
            insideFloorButtons.push_back(inBtn);

            connect(outBtn, &QPushButton::clicked, this, [this, floor]() {
                onFloorRequested(floor, true, "Դրսից կանչվեց");
            });
            connect(inBtn, &QPushButton::clicked, this, [this, floor]() {
                onFloorRequested(floor, false, "Ներսում սեղմվեց");
            });
        }

        floorsColumnsLayout->addLayout(outsideLayout);
        floorsColumnsLayout->addLayout(insideLayout);
        mainLayout->addLayout(floorsColumnsLayout);

        connect(openBtn, &QPushButton::clicked, this, [this]() {
            logic.holdOpenDoors();
            refreshUI();
            statusLabel->setText("Դռները պահվում են բաց։");
        });

        connect(closeBtn, &QPushButton::clicked, this, [this]() {
            if (logic.isOverloaded()) {
                statusLabel->setText("Գերբեռնված է․ դռները չեն փակվում մինչև ուղևոր դուրս գա։");
                return;
            }
            logic.closeDoors();
            refreshUI();
            statusLabel->setText("Դռները փակվեցին։");
        });

        connect(stopBtn, &QPushButton::clicked, this, [this]() {
            logic.emergencyStop();
            refreshUI();
            statusLabel->setText("ՎԹԱՐԱՅԻՆ ԿԱՆԳԱՌ (STOP)։ Հերթը մաքրվեց։");
        });

        connect(&moveTimer, &QTimer::timeout, this, &SimpleQtElevator::onMoveStep);
        moveTimer.start(750);

        connect(&animTimer, &QTimer::timeout, shaftWidget, &ElevatorShaftWidget::advanceAnimation);
        animTimer.start(16);

        connect(&idleTimer, &QTimer::timeout, this, &SimpleQtElevator::onIdleTick);
        idleTimer.start(1000);

        refreshUI();
    }

private slots:
    void onFloorRequested(int floor, bool isOutsideCall, const QString &sourceText) {
        if (!isOutsideCall && !logic.hasPassengers()) {
            statusLabel->setText("Վերելակում մարդ չկա․ ներսի կոճակները հասանելի չեն։");
            return;
        }

        if (isOutsideCall && logic.isFull()) {
            statusLabel->setText(QString("Full (%1/%2 կգ)․ դրսից նոր կանչեր չեն ընդունվում, շարժվում է ներսում սեղմված հարկերով։")
                                     .arg(logic.getCurrentWeight())
                                     .arg(logic.getMaxWeight()));
            return;
        }

        if (logic.isOverloaded()) {
            statusLabel->setText(QString("ԳԵՐԲԵՌՆՎԱԾՈՒԹՅՈՒՆ (%1/%2 կգ)։ Սպասում է ուղևորի դուրս գալուն։")
                                     .arg(logic.getCurrentWeight())
                                     .arg(logic.getMaxWeight()));
            return;
        }

        int prevFloor = logic.getCurrentFloor();
        bool added = logic.addRequest(floor, isOutsideCall);
        refreshUI();

        if (logic.isFull()) {
            statusLabel->setText(QString("Full (%1/%2 կգ)․ շարժվում է ներսում սեղմված հարկերով։")
                                     .arg(logic.getCurrentWeight())
                                     .arg(logic.getMaxWeight()));
            return;
        }

        if (added && floor == prevFloor && logic.getQueue().empty()) {
            statusLabel->setText(QString("%1 %2-րդ հարկում՝ ուղևորները մտան/դուրս եկան (%3 կգ)։")
                                     .arg(sourceText)
                                     .arg(floor)
                                     .arg(logic.getCurrentWeight()));
        } else if (added) {
            statusLabel->setText(QString("%1 %2-րդ հարկը։").arg(sourceText).arg(floor));
        }
    }

    void onMoveStep() {
        if (logic.getIsDoorOpen()) {
            bool overloadedBefore = logic.isOverloaded();
            bool closedNow = logic.updateDoorTimer(750);
            refreshUI();
            if (overloadedBefore && !logic.isOverloaded()) {
                statusLabel->setText("Ավելորդ ուղևորը դուրս եկավ, քաշը կարգավորվեց։");
            } else if (closedNow) {
                if (logic.isFull()) {
                    statusLabel->setText("Full (500/500 կգ)․ դռները փակվեցին, շարժվում է ներսում սեղմված հարկերով։");
                } else {
                    statusLabel->setText("Դռները ավտոմատ փակվեցին, վերելակը պատրաստ է շարժվելու։");
                }
            }
            return;
        }

        if (!logic.canMove()) {
            return;
        }

        int dir = 0;
        bool stoppedAtFloor = logic.stepOneFloor(dir);
        refreshUI();

        if (stoppedAtFloor) {
            if (logic.isOverloaded()) {
                statusLabel->setText(QString("Կանգառ %1-րդ հարկում՝ ԳԵՐԲԵՌՆՎԱԾՈՒԹՅՈՒՆ (%2 կգ)։ Ավելորդ ուղևորը դուրս կգա։")
                                         .arg(logic.getCurrentFloor())
                                         .arg(logic.getCurrentWeight()));
            } else if (logic.isFull()) {
                statusLabel->setText(QString("Կանգառ %1-րդ հարկում՝ Full (%2/%3 կգ)։ Շարժվում է ներսում սեղմված հարկերով։")
                                         .arg(logic.getCurrentFloor())
                                         .arg(logic.getCurrentWeight())
                                         .arg(logic.getMaxWeight()));
            } else if (!logic.hasPassengers() && (logic.getCurrentFloor() == 0 || logic.getCurrentFloor() == 1)) {
                statusLabel->setText(QString("Կանգառ %1-րդ հարկում՝ բոլոր ուղևորները դուրս եկան։")
                                         .arg(logic.getCurrentFloor()));
            } else {
                statusLabel->setText(QString("Կանգառ %1-րդ հարկում՝ դռները բացվեցին, ուղևորները փոխվեցին (%2 մարդ, %3 կգ)։")
                                         .arg(logic.getCurrentFloor())
                                         .arg(logic.getPassengerCount())
                                         .arg(logic.getCurrentWeight()));
            }
        } else if (logic.isFull() && dir < 0) {
            statusLabel->setText(QString("Full (%1/%2 կգ)․ իջնում է ներսում սեղմված հարկերով դեպի %3 (հարկ %4)")
                                     .arg(logic.getCurrentWeight())
                                     .arg(logic.getMaxWeight())
                                     .arg(logic.getTargetFloor())
                                     .arg(logic.getCurrentFloor()));
        } else if (logic.isFull() && dir != 0) {
            statusLabel->setText(QString("Full (%1/%2 կգ)․ շարժվում է ներսում սեղմված հարկով դեպի %3 (հարկ %4)")
                                     .arg(logic.getCurrentWeight())
                                     .arg(logic.getMaxWeight())
                                     .arg(logic.getTargetFloor())
                                     .arg(logic.getCurrentFloor()));
        } else if (dir > 0) {
            statusLabel->setText(QString("Բարձրանում է դեպի %1... Ընթացիկ հարկ՝ %2")
                                     .arg(logic.getTargetFloor())
                                     .arg(logic.getCurrentFloor()));
        } else if (dir < 0) {
            statusLabel->setText(QString("Իջնում է դեպի %1... Ընթացիկ հարկ՝ %2")
                                     .arg(logic.getTargetFloor())
                                     .arg(logic.getCurrentFloor()));
        }
    }

    void onIdleTick() {
        logic.advanceIdleTime(1000);

        if (logic.isIdleTimeoutReached()) {
            bool queuedGround = logic.returnToGroundIfIdle();
            refreshUI();
            if (queuedGround) {
                statusLabel->setText("15 րոպե չօգտագործվելու պատճառով վերելակը փակ դռներով ուղևորվում է 0-րդ հարկ։");
            }
            return;
        }

        refreshUI();
    }

private:
    void refreshUI() {
        floorLabel->setText(QString("Ընթացիկ հարկ՝ %1").arg(logic.getCurrentFloor()));

        if (logic.getCurrentFloor() == ElevatorLogic::MIN_FLOOR) {
            idleLabel->setText("Պարապուրդի թայմեր՝ կանգնեցված է (վերելակը 0-րդ հարկում է)");
        } else {
            int remainingSec = std::max(0, (ElevatorLogic::IDLE_TIMEOUT_MS - logic.getIdleElapsedMs()) / 1000);
            int mins = remainingSec / 60;
            int secs = remainingSec % 60;
            idleLabel->setText(QString("Մինչև 0-րդ հարկ վերադարձ (չօգտագործման դեպքում)՝ %1:%2")
                                 .arg(mins, 2, 10, QChar('0'))
                                 .arg(secs, 2, 10, QChar('0')));
        }

        QString queueStr = "Հերթում սպասող հարկեր՝ ";
        const auto &q = logic.getQueue();
        if (q.empty()) {
            queueStr += "դատարկ է";
        } else {
            for (size_t i = 0; i < q.size(); ++i) {
                queueStr += QString::number(q[i]);
                if (i + 1 < q.size()) {
                    queueStr += ", ";
                }
            }
        }
        queueLabel->setText(queueStr);

        QString fullSuffix = logic.isFull() ? " — Full" : "";
        weightLabel->setText(QString("Ուղևորներ՝ %1 | Բեռնվածություն՝ %2 / %3 կգ%4")
                                 .arg(logic.getPassengerCount())
                                 .arg(logic.getCurrentWeight())
                                 .arg(logic.getMaxWeight())
                                 .arg(fullSuffix));
        weightLabel->setStyleSheet(ElevatorStyles::weightStyle(logic.isOverloaded() || logic.isFull()));

        doorLabel->setText(logic.getIsDoorOpen() ? "Դռները՝ ԲԱՑ" : "Դռները՝ ՓԱԿ");
        doorLabel->setStyleSheet(ElevatorStyles::doorStyle(logic.getIsDoorOpen()));

        bool allowInside = logic.canPressInsideButtons();
        for (QPushButton *btn : insideFloorButtons) {
            btn->setEnabled(allowInside);
        }

        shaftWidget->syncState(
            logic.getCurrentFloor(),
            logic.getPassengerCount(),
            logic.getIsDoorOpen(),
            logic.getIsEmergencyStop(),
            logic.getQueue()
        );
    }
};

#endif
