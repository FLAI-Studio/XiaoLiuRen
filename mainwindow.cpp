#include "mainwindow.h"
#include "lunardate.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QAbstractSlider>
#include <QAbstractItemView>
#include <QAbstractButton>
#include <QLineEdit>
#include <QComboBox>
#include <QTouchEvent>
#include <QMouseEvent>
#include <QApplication>
#include <QFrame>
#include <QDate>
#include <QTime>
#include <QDateTime>
#include <QRegularExpression>
#include <QRandomGenerator>
#include <QSettings>
#include <QMessageBox>
#include <QApplication>
#include <QDir>
#include <QSignalBlocker>

namespace {

constexpr const char* kVersion = "0.2.1";
constexpr const char* kUpdated = "2026/12/03";

QString shichenName(int index)
{
    static const char* const names[13] = {"", "子", "丑", "寅", "卯", "辰", "巳",
                                          "午", "未", "申", "酉", "戌", "亥"};
    if (index < 1 || index > 12)
        return QString();
    return QString::fromUtf8(names[index]) + QString::fromUtf8("时");
}

// 0:00-0:59 与 23:00-23:59 都是子时（1），1:00-2:59 丑时（2），以此类推。
int shichenFromClock(int clockHour)
{
    return ((clockHour + 1) / 2) % 12 + 1;
}

// 手指（或鼠标）按住页面拖动即可滚动。
// 不依赖 QScroller：安卓上触摸事件不一定被合成为鼠标事件，QScroller 的
// TouchGesture / LeftMouseButtonGesture 各管一路，很容易两边都落空；
// 这里直接在应用层同时处理 Touch 与 Mouse 两种输入。
class ScrollDragFilter : public QObject {
public:
    explicit ScrollDragFilter(QScrollArea* area)
        : QObject(area), m_area(area), m_viewport(area->viewport())
    {
        qApp->installEventFilter(this);
    }
    ~ScrollDragFilter() override { qApp->removeEventFilter(this); }

protected:
    bool eventFilter(QObject* obj, QEvent* ev) override
    {
        auto* w = qobject_cast<QWidget*>(obj);
        if (!w || !(w == m_viewport || m_viewport->isAncestorOf(w)))
            return false;

        switch (ev->type()) {
        case QEvent::MouseButtonPress: {
            auto* me = static_cast<QMouseEvent*>(ev);
            if (me->button() != Qt::LeftButton)
                return false;
            if (QDateTime::currentMSecsSinceEpoch() < m_ignoreMouseUntil)
                return true; // 刚结束一次触摸拖动，吞掉 Qt 合成的鼠标点击
            if (isInteractive(w))
                return false;
            begin(me->globalPosition());
            return false;
        }
        case QEvent::MouseMove: {
            if (!m_pressed)
                return false;
            // 安卓上 Qt 把触摸合成成鼠标事件时，move 的 buttons 常常是 0；
            // 只认“按下过左键”的状态，不再要求 buttons 里带 LeftButton。
            return dragTo(static_cast<QMouseEvent*>(ev)->globalPosition());
        }
        case QEvent::MouseButtonRelease: {
            if (!m_pressed)
                return false;
            const bool dragged = m_dragging;
            end();
            return dragged;
        }
        case QEvent::TouchBegin: {
            auto* te = static_cast<QTouchEvent*>(ev);
            if (te->points().isEmpty() || isInteractive(w))
                return false;
            begin(te->points().constFirst().globalPosition());
            return false;
        }
        case QEvent::TouchUpdate: {
            auto* te = static_cast<QTouchEvent*>(ev);
            if (!m_pressed || te->points().isEmpty())
                return false;
            return dragTo(te->points().constFirst().globalPosition());
        }
        case QEvent::TouchEnd: {
            if (!m_pressed)
                return false;
            const bool dragged = m_dragging;
            end();
            if (dragged) {
                m_ignoreMouseUntil = QDateTime::currentMSecsSinceEpoch() + 400;
                return true;
            }
            return false;
        }
        default:
            break;
        }
        return false;
    }

private:
    // 起点落在滑块/按钮/列表/输入框上时不要抢，交给控件自己处理
    bool isInteractive(QWidget* w) const
    {
        for (QWidget* p = w; p && p != m_viewport; p = p->parentWidget()) {
            if (qobject_cast<QAbstractSlider*>(p) || qobject_cast<QAbstractButton*>(p)
                || qobject_cast<QAbstractItemView*>(p) || qobject_cast<QLineEdit*>(p)
                || qobject_cast<QComboBox*>(p))
                return true;
        }
        return false;
    }

    void begin(const QPointF& globalPos)
    {
        m_pressed = true;
        m_dragging = false;
        m_start = globalPos;
        m_startValue = m_area->verticalScrollBar()->value();
    }

    bool dragTo(const QPointF& globalPos)
    {
        const qreal dy = globalPos.y() - m_start.y();
        if (!m_dragging && qAbs(dy) < 8)
            return false; // 小于阈值当作点击，不拦截
        m_dragging = true;
        m_area->verticalScrollBar()->setValue(m_startValue - qRound(dy));
        return true;
    }

    void end()
    {
        m_pressed = false;
        m_dragging = false;
    }

    QScrollArea* m_area;
    QWidget* m_viewport;
    bool m_pressed = false;
    bool m_dragging = false;
    QPointF m_start;
    int m_startValue = 0;
    qint64 m_ignoreMouseUntil = 0;
};

} // namespace

// ==================== 构造函数 ====================
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowTitle(QString::fromUtf8("九宫小六壬 v") + QString::fromUtf8(kVersion));
    resize(520, 820);

    // ---------- 顶部标题 ----------
    QLabel* title = new QLabel(QString::fromUtf8("🔮 九宫小六壬"));
    title->setAlignment(Qt::AlignCenter);
    QFont titleFont = title->font();
    titleFont.setPointSize(22);
    titleFont.setBold(true);
    title->setFont(titleFont);

    QLabel* subtitle = new QLabel(QString::fromUtf8("掌中掐算 · 诸葛马前课 · 仅供娱乐"));
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet("color: #888; font-size: 12px;");

    todayLabel = new QLabel();
    todayLabel->setAlignment(Qt::AlignCenter);
    todayLabel->setStyleSheet("color: #888; font-size: 12px;");

    // ---------- 输入区 ----------
    auto makeRow = [this](const QString& text, QSlider*& slider, QLabel*& label, int max) {
        slider = new QSlider(Qt::Horizontal);
        slider->setRange(1, max);
        slider->setValue(1);
        slider->setTickInterval(1);
        slider->setTickPosition(QSlider::TicksBelow);
        label = new QLabel("1");
        label->setFixedWidth(32);
        label->setAlignment(Qt::AlignCenter);
        connect(slider, &QSlider::valueChanged, this, [label](int v) {
            label->setText(QString::number(v));
        });
        QHBoxLayout* row = new QHBoxLayout();
        row->addWidget(new QLabel(text), 0);
        row->addWidget(slider, 1);
        row->addWidget(label, 0);
        return row;
    };

    QVBoxLayout* inputLayout = new QVBoxLayout();
    inputLayout->setSpacing(10);
    inputLayout->addLayout(makeRow(QString::fromUtf8("月（农历 1-12）："), monthSlider, monthLabel, 12));
    inputLayout->addLayout(makeRow(QString::fromUtf8("日（农历 1-30）："), daySlider, dayLabel, 30));
    inputLayout->addLayout(makeRow(QString::fromUtf8("时辰（1-12）："), hourSlider, hourLabel, 12));

    QGroupBox* inputBox = new QGroupBox(QString::fromUtf8("起卦参数"));
    inputBox->setLayout(inputLayout);

    // ---------- 按钮区 ----------
    QPushButton* btnDivinate = new QPushButton(QString::fromUtf8("✅开始占卜"));
    QPushButton* btnRandom   = new QPushButton(QString::fromUtf8("🎲随机起卦"));
    QPushButton* btnToday    = new QPushButton(QString::fromUtf8("📅今日运势"));
    QPushButton* btnClear    = new QPushButton(QString::fromUtf8("❌清空"));
    btnDivinate->setMinimumHeight(44);
    btnRandom->setMinimumHeight(44);
    btnToday->setMinimumHeight(44);
    btnClear->setMinimumHeight(44);
    connect(btnDivinate, &QPushButton::clicked, this, &MainWindow::onDivinate);
    connect(btnRandom,   &QPushButton::clicked, this, &MainWindow::onRandom);
    connect(btnToday,    &QPushButton::clicked, this, &MainWindow::onToday);
    connect(btnClear,    &QPushButton::clicked, this, &MainWindow::onClear);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addWidget(btnDivinate);
    btnLayout->addWidget(btnRandom);
    btnLayout->addWidget(btnToday);
    btnLayout->addWidget(btnClear);

    // ---------- 九宫格可视化 ----------
    QGroupBox* gridBox = new QGroupBox(QString::fromUtf8("九宫格"));
    QGridLayout* gridLayout = new QGridLayout(gridBox);
    gridLayout->setSpacing(4);
    for (int i = 0; i < 9; ++i) {
        gridCell[i] = new QLabel(QString::number(i + 1) + "\n"
                                 + QString::fromUtf8(PALACES[i].name));
        gridCell[i]->setAlignment(Qt::AlignCenter);
        gridCell[i]->setMinimumSize(60, 60);
        gridCell[i]->setWordWrap(true);
        gridLayout->addWidget(gridCell[i], i / 3, i % 3);
    }

    // ---------- 结果区 ----------
    QVBoxLayout* resultLayout = new QVBoxLayout();
    for (int i = 0; i < 3; ++i) {
        card[i] = new QLabel();
        card[i]->setWordWrap(true);
        card[i]->setMinimumHeight(78);
        resultLayout->addWidget(card[i]);
    }
    summaryLabel = new QLabel("—");
    summaryLabel->setWordWrap(true);
    summaryLabel->setStyleSheet("font-weight: bold; font-size: 14px;");
    resultLayout->addWidget(summaryLabel);

    QGroupBox* resultBox = new QGroupBox(QString::fromUtf8("占卜结果"));
    resultBox->setLayout(resultLayout);

    // ---------- 历史记录 ----------
    historyList = new QListWidget();
    historyList->setMaximumHeight(130);
    // 历史列表也支持手指滑动（页面本身由 ScrollDragFilter 处理）
    QScroller::grabGesture(historyList->viewport(), QScroller::TouchGesture);
    connect(historyList, &QListWidget::itemClicked, this, &MainWindow::onHistoryItemClicked);
    connect(historyList, &QListWidget::currentRowChanged,
            this, &MainWindow::onHistorySelectionChanged);

    btnDeleteHistory = new QPushButton(QString::fromUtf8("🗑删除选中"));
    btnDeleteHistory->setEnabled(false);
    connect(btnDeleteHistory, &QPushButton::clicked, this, &MainWindow::onDeleteHistory);

    QVBoxLayout* historyLayout = new QVBoxLayout();
    historyLayout->addWidget(historyList);
    historyLayout->addWidget(btnDeleteHistory);
    QGroupBox* historyBox = new QGroupBox(QString::fromUtf8("历史记录"));
    historyBox->setLayout(historyLayout);

    // ---------- 底部工具栏 ----------
    themeCheck = new QCheckBox(QString::fromUtf8("🌙暗色模式"));
    connect(themeCheck, &QCheckBox::toggled, this, &MainWindow::onToggleTheme);

    QHBoxLayout* toolLayout = new QHBoxLayout();
    toolLayout->addWidget(themeCheck);
    toolLayout->addStretch();

    // ---------- 底部信息 ----------
    QLabel* footer = new QLabel(
        QString::fromUtf8("本程序仅为一个数字小游戏，内容仅供娱乐；封建迷信不可取，请相信科学\n\n"
                          "版本：v%1\n"
                          "开发者：Byjsmc\n"
                          "数据提供：Adam\n"
                          "最后更新于：%2")
            .arg(QString::fromUtf8(kVersion), QString::fromUtf8(kUpdated)));
    footer->setStyleSheet("color: gray; font-size: 11px;");
    footer->setWordWrap(true);

    // ---------- 主布局 ----------
    QWidget* central = new QWidget();
    QVBoxLayout* mainLayout = new QVBoxLayout(central);
    mainLayout->setSpacing(8);
    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);
    mainLayout->addWidget(todayLabel);
    mainLayout->addWidget(inputBox);
    mainLayout->addLayout(btnLayout);
    mainLayout->addWidget(gridBox);
    mainLayout->addWidget(resultBox);
    mainLayout->addWidget(historyBox);
    mainLayout->addLayout(toolLayout);
    mainLayout->addWidget(footer);
    mainLayout->addStretch();

    // 内容比窗口高时允许滚动，小屏 / 横屏也能看到底部
    QScrollArea* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidget(central);
    setCentralWidget(scrollArea);

    // 手指 / 鼠标按住页面拖动即可滚动（见 ScrollDragFilter）
    new ScrollDragFilter(scrollArea);

    // ---------- 加载配置 ----------
    loadConfig();
    loadHistory();
    refreshTodayLabel();
}

MainWindow::~MainWindow()
{
    saveConfig();
    saveHistory();
}

// ==================== 工具函数 ====================

QString MainWindow::natureColor(const char* nature) const
{
    QString n = QString::fromUtf8(nature);
    if (n == QString::fromUtf8("吉"))
        return "#2e7d32";
    if (n == QString::fromUtf8("凶"))
        return "#c62828";
    return "#ef6c00";
}

QString MainWindow::comprehensive(int s1, int s2, int s3) const
{
    int good = 0, bad = 0, plain = 0;
    const int steps[3] = {s1, s2, s3};
    for (int i = 0; i < 3; ++i) {
        const QString n = QString::fromUtf8(PALACES[steps[i] - 1].nature);
        if (n == QString::fromUtf8("吉"))
            ++good;
        else if (n == QString::fromUtf8("凶"))
            ++bad;
        else
            ++plain;
    }

    if (good == 3)
        return QString::fromUtf8("三宫皆吉！运势亨通，诸事顺遂，放手作为必有所获。");
    if (bad == 3)
        return QString::fromUtf8("三宫皆凶。运势低迷，宜静不宜动，凡事忍让、暂缓决策。");
    if (plain == 3)
        return QString::fromUtf8("三宫皆平。运势平平，无大起大落，按部就班即可。");

    if (good == 2 && bad == 1)
        return QString::fromUtf8("两吉一凶。整体向好，但暗藏阻碍，后期需谨慎应对。");
    if (good == 2 && plain == 1)
        return QString::fromUtf8("两吉一平。整体顺遂，另有一宫平淡，稳中求进即可。");
    if (bad == 2 && good == 1)
        return QString::fromUtf8("两凶一吉。先难后易，初期坎坷，坚持终有转机。");
    if (bad == 2 && plain == 1)
        return QString::fromUtf8("两凶一平。阻碍较多，另有一宫平淡，宜守不宜攻。");
    if (good == 1 && plain == 2)
        return QString::fromUtf8("一吉两平。吉兆尚存，其余平淡，顺势而为、不必强求。");
    if (bad == 1 && plain == 2)
        return QString::fromUtf8("一凶两平。小有阻碍，整体平淡，谨慎行事即可化解。");

    return QString::fromUtf8("吉凶参半。事在人为，保持平常心，顺势而为即可。");
}

QString MainWindow::cellStyle(bool hit, const QString& hitColor) const
{
    if (hit) {
        return QString("border:2px solid %1; border-radius:6px; padding:4px; "
                       "background:%1; color:white; font-size:12px; font-weight:bold;")
            .arg(hitColor);
    }
    if (darkTheme) {
        return "border:1px solid #555; border-radius:6px; padding:4px; "
               "background:#353535; color:#eee; font-size:12px;";
    }
    return "border:1px solid #ccc; border-radius:6px; padding:4px; "
           "background:#fafafa; color:#333; font-size:12px;";
}

void MainWindow::refreshGrid(int s1, int s2, int s3)
{
    const int hit[3] = {s1, s2, s3};
    for (int i = 0; i < 9; ++i) {
        bool isHit = false;
        QString hitColor;
        for (int k = 0; k < 3; ++k) {
            if (i + 1 == hit[k]) {
                isHit = true;
                hitColor = natureColor(PALACES[i].nature);
            }
        }
        gridCell[i]->setStyleSheet(cellStyle(isHit, hitColor));
    }
}

void MainWindow::replaceCard(QLabel* card, const QString& title, const Palace& p)
{
    const QString accent = natureColor(p.nature);
    const QString bg     = darkTheme ? "#353535" : "#fafafa";
    const QString strong = darkTheme ? "#f2f2f2" : "#222222";
    const QString body   = darkTheme ? "#cccccc" : "#333333";
    const QString hint   = darkTheme ? "#9a9a9a" : "#555555";
    const QString advice = QString::fromUtf8("💡 ") + QString::fromUtf8(p.advice);

    const QString head = QString(
                             "<div style='border-left:5px solid %1; padding:6px 10px; "
                             "background:%2; border-radius:4px;'>"
                             "<b style='color:%3;'>%4</b> "
                             "<span style='color:%5;'>【%6 · %7】</span><br>"
                             "<span style='font-size:13px; color:%8;'>%9</span><br>")
                             .arg(accent, bg, strong, title, accent,
                                  QString::fromUtf8(p.nature),
                                  QString::fromUtf8(p.name),
                                  body,
                                  QString::fromUtf8(p.meaning));

    card->setText(head
                  + QString("<span style='color:%1; font-size:11px;'>%2</span></div>")
                        .arg(hint, advice));
}

// ==================== 占卜逻辑 ====================

void MainWindow::onDivinate()
{
    runDivination(monthSlider->value(), daySlider->value(), hourSlider->value());
}

void MainWindow::onRandom()
{
    const int month = QRandomGenerator::global()->bounded(1, 13);
    const int day   = QRandomGenerator::global()->bounded(1, 31);
    const int hour  = QRandomGenerator::global()->bounded(1, 13);
    monthSlider->setValue(month);
    daySlider->setValue(day);
    hourSlider->setValue(hour);
    runDivination(month, day, hour);
}

void MainWindow::onToday()
{
    const QDate today = QDate::currentDate();
    const QTime now = QTime::currentTime();
    const lunar::LunarDate lunarDate = lunar::fromSolar(today);
    if (!lunarDate.valid()) {
        QMessageBox::warning(this, QString::fromUtf8("日期超出范围"),
                             QString::fromUtf8("当前日期超出农历换算范围（1900-2100）。"));
        return;
    }

    const int month = lunarDate.month;
    const int day   = lunarDate.day;
    const int hour  = shichenFromClock(now.hour());

    monthSlider->setValue(month);
    daySlider->setValue(day);
    hourSlider->setValue(hour);
    refreshTodayLabel();
    runDivination(month, day, hour);
}

void MainWindow::runDivination(int month, int day, int hour)
{
    int s1, s2, s3;
    divinate(month, day, hour, s1, s2, s3);
    renderResult(month, day, hour, s1, s2, s3);
    appendHistory(month, day, hour, s1, s2, s3);
}

void MainWindow::renderResult(int month, int day, int hour, int s1, int s2, int s3)
{
    lastMonth = month;
    lastDay   = day;
    lastHour  = hour;
    lastS1    = s1;
    lastS2    = s2;
    lastS3    = s3;
    hasResult = true;

    const QString titles[3] = {
        QString::fromUtf8("初宫（月 %1 · 起因）").arg(month),
        QString::fromUtf8("中宫（日 %1 · 过程）").arg(day),
        QString::fromUtf8("末宫（%1 · 结局）").arg(shichenName(hour))
    };
    replaceCard(card[0], titles[0], PALACES[s1 - 1]);
    replaceCard(card[1], titles[1], PALACES[s2 - 1]);
    replaceCard(card[2], titles[2], PALACES[s3 - 1]);

    refreshGrid(s1, s2, s3);

    summaryLabel->setText(QString::fromUtf8("🔮 %1\n📌 末宫建议：%2")
                              .arg(comprehensive(s1, s2, s3),
                                   QString::fromUtf8(PALACES[s3 - 1].advice)));
}

void MainWindow::appendHistory(int month, int day, int hour, int s1, int s2, int s3)
{
    const QString record =
        QString::fromUtf8("[%1] 农历 %2/%3 %4时辰 → %5 · %6 · %7")
            .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
            .arg(month).arg(day).arg(hour)
            .arg(QString::fromUtf8(PALACES[s1 - 1].name),
                 QString::fromUtf8(PALACES[s2 - 1].name),
                 QString::fromUtf8(PALACES[s3 - 1].name));

    history.append(record);
    historyList->addItem(record);
    while (history.size() > kMaxHistory) {
        history.removeFirst();
        delete historyList->takeItem(0);
    }
    historyList->scrollToBottom();
    saveHistory();
}

void MainWindow::refreshTodayLabel()
{
    const QDate today = QDate::currentDate();
    const QTime now = QTime::currentTime();
    const lunar::LunarDate lunarDate = lunar::fromSolar(today);
    if (!lunarDate.valid()) {
        todayLabel->setText(QString::fromUtf8("今天是 %1").arg(today.toString("yyyy-MM-dd")));
        return;
    }
    todayLabel->setText(QString::fromUtf8("今天是 %1 · 农历%2 · %3")
                            .arg(today.toString("yyyy-MM-dd"),
                                 lunar::toString(lunarDate),
                                 shichenName(shichenFromClock(now.hour()))));
}

// ==================== 清空 ====================

void MainWindow::onClear()
{
    const QMessageBox::StandardButton ret =
        QMessageBox::question(this, QString::fromUtf8("确认清空"),
                              QString::fromUtf8("确定要清空所有历史记录吗？此操作不可撤销。"),
                              QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;

    for (int i = 0; i < 3; ++i)
        card[i]->clear();
    summaryLabel->clear();
    historyList->clear();
    history.clear();
    refreshGrid(0, 0, 0);
    hasResult = false;
    lastS1 = lastS2 = lastS3 = 0;
    btnDeleteHistory->setEnabled(false);
    saveHistory();
}

// ==================== 历史记录管理 ====================

void MainWindow::onHistoryItemClicked(QListWidgetItem* item)
{
    if (!item)
        return;

    // 点击历史条目回看当时的卦象（格式：[时间] 农历 m/d h时辰 → ...）
    static const QRegularExpression re(QString::fromUtf8("农历 (\\d+)/(\\d+) (\\d+)时辰"));
    const QRegularExpressionMatch match = re.match(item->text());
    if (match.hasMatch()) {
        const int month = match.captured(1).toInt();
        const int day   = match.captured(2).toInt();
        const int hour  = match.captured(3).toInt();
        if (month >= 1 && month <= 12 && day >= 1 && day <= 30
            && hour >= 1 && hour <= 12) {
            monthSlider->setValue(month);
            daySlider->setValue(day);
            hourSlider->setValue(hour);
            int s1, s2, s3;
            divinate(month, day, hour, s1, s2, s3);
            renderResult(month, day, hour, s1, s2, s3);
        }
    }
    btnDeleteHistory->setEnabled(true);
}

void MainWindow::onHistorySelectionChanged()
{
    btnDeleteHistory->setEnabled(historyList->currentRow() >= 0);
}

void MainWindow::onDeleteHistory()
{
    const int row = historyList->currentRow();
    if (row < 0 || row >= historyList->count() || row >= history.size())
        return;

    const QMessageBox::StandardButton ret =
        QMessageBox::question(this, QString::fromUtf8("删除历史"),
                              QString::fromUtf8("确定删除这条记录吗？"),
                              QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;

    history.removeAt(row);
    delete historyList->takeItem(row);

    if (historyList->count() == 0) {
        btnDeleteHistory->setEnabled(false);
    } else {
        historyList->setCurrentRow(qMin(row, historyList->count() - 1));
    }
    saveHistory();
}

// ==================== 暗色模式 ====================

void MainWindow::onToggleTheme()
{
    darkTheme = themeCheck->isChecked();
    applyTheme(darkTheme);
    saveConfig();
}

void MainWindow::applyTheme(bool dark)
{
    darkTheme = dark;
    if (dark) {
        qApp->setStyleSheet(
            "QMainWindow, QWidget { background-color: #2b2b2b; color: #eee; }"
            "QGroupBox { border: 1px solid #555; border-radius: 8px; "
            "            font-weight: bold; font-size: 14px; margin-top: 8px; color: #ddd; }"
            "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; }"
            "QSlider::groove:horizontal { height: 10px; background: #555; border-radius: 5px; }"
            "QSlider::handle:horizontal { width: 40px; height: 40px; "
            "            background: #5b8def; border-radius: 20px; margin: -15px 0; }"
            "QPushButton { background: #3a6bc7; color: white; border-radius: 9px; font-size: 15px; }"
            "QPushButton:pressed { background: #2a4fa0; }"
            "QPushButton:disabled { background: #444; color: #888; }"
            "QListWidget { background: #353535; color: #eee; border: 1px solid #555; border-radius: 4px; }"
            "QLabel { color: #eee; }"
            "QScrollArea, QScrollArea > QWidget > QWidget { background-color: #2b2b2b; }");
    } else {
        qApp->setStyleSheet(
            "QSlider::groove:horizontal { height: 10px; background: #ddd; border-radius: 5px; }"
            "QSlider::handle:horizontal { width: 40px; height: 40px; "
            "            background: #5b8def; border-radius: 20px; margin: -15px 0; }"
            "QPushButton { background: #5b8def; color: white; border-radius: 9px; font-size: 15px; }"
            "QPushButton:pressed { background: #3a6bc7; }"
            "QGroupBox { font-weight: bold; font-size: 14px; border: 1px solid #ccc; "
            "            border-radius: 8px; margin-top: 8px; }"
            "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; }");
    }

    // 主题切换后重绘已显示的结果，避免浅色底 + 浅色字
    if (hasResult)
        renderResult(lastMonth, lastDay, lastHour, lastS1, lastS2, lastS3);
    else
        refreshGrid(0, 0, 0);
}

// ==================== 配置持久化 ====================

void MainWindow::saveConfig()
{
    QSettings settings("Byjsmc", "XiaoLiuRen");
    settings.setValue("darkTheme", darkTheme);
    settings.setValue("month", monthSlider->value());
    settings.setValue("day", daySlider->value());
    settings.setValue("hour", hourSlider->value());
}

void MainWindow::loadConfig()
{
    QSettings settings("Byjsmc", "XiaoLiuRen");
    darkTheme = settings.value("darkTheme", false).toBool();

    // 恢复控件期间不要触发 onToggleTheme()/saveConfig()，否则会把默认值写回配置。
    {
        const QSignalBlocker blocker(themeCheck);
        themeCheck->setChecked(darkTheme);
    }

    const int m = settings.value("month", 1).toInt();
    const int d = settings.value("day", 1).toInt();
    const int h = settings.value("hour", 1).toInt();
    monthSlider->setValue(qBound(1, m, 12));
    daySlider->setValue(qBound(1, d, 30));
    hourSlider->setValue(qBound(1, h, 12));

    applyTheme(darkTheme);
}

void MainWindow::saveHistory()
{
    QSettings settings("Byjsmc", "XiaoLiuRen");
    QStringList list;
    list.reserve(history.size());
    for (const auto& s : history)
        list.append(s);
    settings.setValue("history", list);
}

void MainWindow::loadHistory()
{
    QSettings settings("Byjsmc", "XiaoLiuRen");
    const QStringList list = settings.value("history").toStringList();
    history.clear();
    historyList->clear();
    for (const auto& s : list) {
        history.append(s);
        historyList->addItem(s);
    }
    while (history.size() > kMaxHistory) {
        history.removeFirst();
        delete historyList->takeItem(0);
    }
    btnDeleteHistory->setEnabled(false);
}
