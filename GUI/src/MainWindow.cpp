#include <QApplication>
#include <QStyleFactory>
#include <QFontDatabase>
#include <QSpacerItem>
#include <QMessageBox>
#include <QThread>
#include <QMetaObject>
#include <QRegularExpressionValidator>

#include "MainWindow.h"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_facade(std::make_unique<core::ScanFacade>())
{
    setWindowTitle("BockerScanner v1.0");
    setMinimumSize(900, 700);
    setupStyles();
    setupUi();

    // progress scanner -> в GUI
    m_facade->setProgressCallback([this](int percent, size_t found) {
        QMetaObject::invokeMethod(this, [this, percent, found]() {
            onScanProgress(percent, found);
            }, Qt::QueuedConnection);
        });

    refreshProcessList();
    setProcess();
}

MainWindow::~MainWindow() = default;

void MainWindow::setupStyles()
{
    QString qss = R"(
        QMainWindow { background-color: #1e1e1e; }
        QWidget { font-family: "Segoe UI", sans-serif; font-size: 13px; color: #cccccc; }
        QGroupBox { background-color: #252526; border: 1px solid #3e3e42; border-radius: 6px; margin-top: 1.5ex; padding-top: 10px; }
        QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; padding: 0 5px; left: 10px; color: #888888; font-weight: bold; text-transform: uppercase; }
        QLineEdit, QComboBox { background-color: #1e1e1e; border: 1px solid #3e3e42; border-radius: 4px; padding: 4px 8px; color: #ffffff; selection-background-color: #2e7d32; }
        QLineEdit:focus, QComboBox:focus { border: 1px solid #4caf50; }
        QPushButton { background-color: #333333; border: 1px solid #3e3e42; border-radius: 4px; padding: 6px 12px; color: #dddddd; }
        QPushButton:hover { background-color: #404040; }
        QPushButton:pressed { background-color: #2a2a2a; }
        QPushButton#btnAttach { background-color: #2e7d32; border: none; color: white; }
        QPushButton#btnAttach:hover { background-color: #388e3c; }
        QPushButton#btnFirstScan { background-color: #2e7d32; font-weight: bold; color: white; padding: 8px 20px; }
        QPushButton#btnNextScan { background-color: #1a3a5a; color: white; padding: 8px 20px; }
        QRadioButton { spacing: 5px; }
        QRadioButton::indicator { width: 14px; height: 14px; }
        QRadioButton::indicator:checked { background-color: #4caf50; border: 2px solid #4caf50; border-radius: 7px; }
        QRadioButton::indicator:unchecked { border: 2px solid #555; border-radius: 7px; }
        QTableWidget { background-color: #1e1e1e; alternate-background-color: #232323; border: none; gridline-color: #333333; selection-background-color: #2e7d32; selection-color: white; }
        QHeaderView::section { background-color: #252526; color: #888888; border: none; border-bottom: 1px solid #3e3e42; padding: 6px; font-weight: bold; text-transform: uppercase; }
        QTableCornerButton::section { background-color: #252526; border: none; }
        QStatusBar { background-color: #1e1e1e; border-top: 1px solid #3e3e42; color: #888888; }
        QProgressBar { border: 1px solid #3e3e42; border-radius: 4px; text-align: center; background-color: #1e1e1e; color: white; height: 16px; }
        QProgressBar::chunk { background-color: #4caf50; border-radius: 3px; }
    )";
    this->setStyleSheet(qss);
}

void MainWindow::setupUi()
{
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    mainLayout->setSpacing(15);

    mainLayout->addWidget(createTargetProcessGroup());
    mainLayout->addWidget(createSearchGroup());
    mainLayout->addWidget(createResultsGroup(), 1);
    mainLayout->addWidget(createFooterGroup());

    QStatusBar* sb = statusBar();

    m_lblStatus = new QLabel();
    m_lblStatus->setStyleSheet("color: #4caf50; font-weight: bold;");

    QWidget* progressContainer = new QWidget();
    QHBoxLayout* progressLayout = new QHBoxLayout(progressContainer);
    progressLayout->setContentsMargins(0, 0, 0, 0);

    m_lblPercent = new QLabel();
    m_progressBar = new QProgressBar();
    m_progressBar->setFixedWidth(200);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);

    progressLayout->addWidget(m_lblPercent);
    progressLayout->addWidget(m_progressBar);

    sb->addWidget(m_lblStatus);
    sb->addPermanentWidget(progressContainer);
}

QWidget* MainWindow::createTargetProcessGroup()
{
    QGroupBox* group = new QGroupBox("Целевой процесс");
    QHBoxLayout* layout = new QHBoxLayout(group);
    layout->setSpacing(15);

    layout->addWidget(new QLabel("Процесс:"));
    m_cbProcess = new QComboBox();
    m_cbProcess->setFixedWidth(220);
    layout->addWidget(m_cbProcess);

    layout->addWidget(new QLabel("PID:"));
    m_lblPid = new QLabel("-");
    m_lblPid->setStyleSheet("color: #4caf50; font-weight: bold;");
    layout->addWidget(m_lblPid);

    QPushButton* btnAttach = new QPushButton("Прикрепиться");
    btnAttach->setObjectName("btnAttach");
    layout->addWidget(btnAttach);
    connect(btnAttach, &QPushButton::clicked, this, &MainWindow::onAttachClicked);

    layout->addStretch();

    m_lblRegion = new QLabel();

    layout->addWidget(new QLabel("ОС: " + QSysInfo::prettyProductName() + ", архитектура: " + QSysInfo::currentCpuArchitecture()));
    layout->addWidget(m_lblRegion);

    QLabel* lblAttached = new QLabel("● Attached");
    lblAttached->setStyleSheet("color: #4caf50; font-weight: bold;");
    layout->addWidget(lblAttached);

    return group;
}

QWidget* MainWindow::createSearchGroup()
{
    QGroupBox* group = new QGroupBox("Поиск");
    QHBoxLayout* layout = new QHBoxLayout(group);
    layout->setSpacing(15);

    layout->addWidget(new QLabel("Значение:"));
    m_leValue = new QLineEdit("100");
    m_leValue->setStyleSheet("border: 1px solid #4caf50;");
    m_leValue->setFixedWidth(140);
    layout->addWidget(m_leValue);

    layout->addWidget(new QLabel("Тип:"));
    m_cbType = new QComboBox();
    m_cbType->addItems({ "int8", "int16", "int32", "int64", "float", "double", "string", "bytes" });
    m_cbType->setCurrentText("int32");
    m_cbType->setFixedWidth(90);
    layout->addWidget(m_cbType);

    layout->addStretch();

    m_btnFirstScan = new QPushButton("Первый скан");
    m_btnFirstScan->setObjectName("btnFirstScan");
    connect(m_btnFirstScan, &QPushButton::clicked, this, &MainWindow::onFirstScanClicked);
    layout->addWidget(m_btnFirstScan);

    m_btnNextScan = new QPushButton("Следующий скан");
    m_btnNextScan->setObjectName("btnNextScan");
    connect(m_btnNextScan, &QPushButton::clicked, this, &MainWindow::onNextScanClicked);
    layout->addWidget(m_btnNextScan);

    return group;
}

QWidget* MainWindow::createResultsGroup()
{
    QGroupBox* group = new QGroupBox("");
    QVBoxLayout* layout = new QVBoxLayout(group);
    layout->setContentsMargins(5, 5, 5, 5);

    m_resultsTable = new QTableWidget();
    m_resultsTable->setColumnCount(6);
    m_resultsTable->setHorizontalHeaderLabels({ "АДРЕС", "ЗНАЧЕНИЕ", "ПРЕД.", "ТИП", "РЕГИОН", "СТАТУС" });

    m_resultsTable->verticalHeader()->setVisible(false);
    m_resultsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_resultsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_resultsTable->setShowGrid(false);
    m_resultsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_resultsTable->setAlternatingRowColors(true);

    layout->addWidget(m_resultsTable);
    return group;
}

QWidget* MainWindow::createFooterGroup()
{
    QWidget* container = new QWidget();
    QHBoxLayout* layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);

    QPushButton* btnChange = new QPushButton("Изменить");
    btnChange->setStyleSheet("background-color: #1a237e; color: #90caf9; border: 1px solid #283593;");
    connect(btnChange, &QPushButton::clicked, this, &MainWindow::onChangeClicked);

    QPushButton* btnDelete = new QPushButton("Удалить");
    btnDelete->setStyleSheet("background-color: #b71c1c; color: white; border: none;");
    connect(btnDelete, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);

    layout->addWidget(new QPushButton("Закрепить"));
    layout->addWidget(btnChange);
    layout->addWidget(btnDelete);

    return container;
}

void MainWindow::refreshProcessList()
{
    m_cbProcess->clear();
    auto procs = m_facade->listProcesses();
    for (const auto& p : procs)
    {
        QString label = QString("%1 (PID: %2)").arg(QString::fromStdString(p.name)).arg(p.pid);
        m_cbProcess->addItem(label, static_cast<uint>(p.pid));
    }
}

void MainWindow::setProcess()
{
    m_lblPid->setText("-");
    m_lblStatus->setText("Не прикреплён");
    setBusy(false);
}

void MainWindow::onAttachClicked()
{
    if (m_cbProcess->count() == 0) return;

    const uint pid = m_cbProcess->currentData().toUInt();
    if (pid == 0) return;

    if (m_facade->attach(pid))
    {
        m_lblPid->setText(QString::number(pid));
        m_lblStatus->setText("Прикреплён к PID " + QString::number(pid));
        m_lblStatus->setStyleSheet("color: #4caf50; font-weight: bold;");
        clearResults();
        m_hasFirstScan = false;
    }
    else
    {
        QMessageBox::warning(this, "Ошибка", "Не удалось прикрепиться к процессу.\nЗапустите программу от имени администратора.");
        m_lblStatus->setText("Ошибка прикрепления");
        m_lblStatus->setStyleSheet("color: #e57373; font-weight: bold;");
    }
}

core::ValueType MainWindow::currentValueType() const
{
    const QString t = m_cbType->currentText();
    if (t == "int8")   return core::ValueType::Int8;
    if (t == "int16")  return core::ValueType::Int16;
    if (t == "int32")  return core::ValueType::Int32;
    if (t == "int64")  return core::ValueType::Int64;
    if (t == "float")  return core::ValueType::Float;
    if (t == "double") return core::ValueType::Double;
    if (t == "string") return core::ValueType::String;
    return core::ValueType::Bytes;
}

QString MainWindow::typeToString(core::ValueType t) const
{
    switch (t)
    {
    case core::ValueType::Int8:   return "int8";
    case core::ValueType::Int16:  return "int16";
    case core::ValueType::Int32:  return "int32";
    case core::ValueType::Int64:  return "int64";
    case core::ValueType::Float:  return "float";
    case core::ValueType::Double: return "double";
    case core::ValueType::String: return "string";
    case core::ValueType::Bytes:  return "bytes";
    }
    return "?";
}

bool MainWindow::parseValueFromInput(core::ScanValue& out) const
{
    const QString text = m_leValue->text().trimmed();
    const core::ValueType t = currentValueType();

    bool ok = false;

    if (t == core::ValueType::Float || t == core::ValueType::Double)
    {
        double v = text.toDouble(&ok);
        if (!ok) return false;
        out = core::ScanValue::makeNumber(t, v);
        return true;
    }

    if (t == core::ValueType::String)
    {
        out = core::ScanValue::makeString(text.toStdString());
        return true;
    }

    if (t == core::ValueType::Bytes)
    {
        std::vector<uint8_t> bytes;
        for (const QString& part : text.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts))
        {
            bool bok = false;
            uint b = part.toUInt(&bok, 16);
            if (!bok || b > 0xFF) return false;
            bytes.push_back(static_cast<uint8_t>(b));
        }
        if (bytes.empty()) return false;
        out = core::ScanValue::makeBytes(std::move(bytes));
        return true;
    }

    long long v = text.toLongLong(&ok, 10);
    if (!ok) return false;
    out = core::ScanValue::makeNumber(t, v);
    return true;
}

QString MainWindow::formatValue(const core::ScanResult& r, core::ValueType type) const
{
    if (r.m_previousValue.empty()) return "?";

    if (type == core::ValueType::Float && r.m_previousValue.size() == sizeof(float))
    {
        float f; std::memcpy(&f, r.m_previousValue.data(), sizeof(f));
        return QString::number(f);
    }
    if (type == core::ValueType::Double && r.m_previousValue.size() == sizeof(double))
    {
        double d; std::memcpy(&d, r.m_previousValue.data(), sizeof(d));
        return QString::number(d);
    }
    if (type == core::ValueType::String)
        return QString::fromStdString(std::string(r.m_previousValue.begin(), r.m_previousValue.end()));
    if (type == core::ValueType::Bytes)
    {
        QString s;
        for (auto b : r.m_previousValue) s += QString("%1 ").arg(b, 2, 16, QChar('0')).toUpper();
        return s.trimmed();
    }

    int64_t v = 0;
    std::memcpy(&v, r.m_previousValue.data(), std::min<size_t>(r.m_previousValue.size(), sizeof(v)));
    return QString::number(v);
}

void MainWindow::onFirstScanClicked()
{
    if (!m_facade->isAttached())
    {
        QMessageBox::information(this, "Внимание", "Сначала прикрепитесь к процессу.");
        return;
    }

    core::ScanValue value;
    if (!parseValueFromInput(value))
    {
        QMessageBox::warning(this, "Ошибка", "Не удалось разобрать значение для выбранного типа.");
        return;
    }

    setBusy(true);
    m_lblStatus->setText("Сканирование...");
    m_lblStatus->setStyleSheet("color: #ffb74d; font-weight: bold;");

    QThread* thread = QThread::create([this, value]() {
        m_session = m_facade->startFirstScan(value.m_type, value);
        m_hasFirstScan = true;

        QMetaObject::invokeMethod(this, [this]() {
            setBusy(false);
            refreshResultsTable();
            m_lblStatus->setText(QString("Первый скан завершён. Найдено: %1").arg(m_session.count()));
            m_lblStatus->setStyleSheet("color: #4caf50; font-weight: bold;");
            }, Qt::QueuedConnection);
        });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

void MainWindow::onNextScanClicked()
{
    if (!m_facade->isAttached()) return;
    if (!m_hasFirstScan)
    {
        QMessageBox::information(this, "Внимание", "Сначала выполните первый скан.");
        return;
    }

    core::ScanValue value;
    if (!parseValueFromInput(value))
    {
        QMessageBox::warning(this, "Ошибка", "Не удалось разобрать значение для выбранного типа.");
        return;
    }

    setBusy(true);
    m_lblStatus->setText("Фильтрация...");
    m_lblStatus->setStyleSheet("color: #ffb74d; font-weight: bold;");

    QThread* thread = QThread::create([this, value]() {
        core::ScanSession next = m_facade->refineScan(core::ScanCompare::Equal, value);
        m_session = std::move(next);

        QMetaObject::invokeMethod(this, [this]() {
            setBusy(false);
            refreshResultsTable();
            m_lblStatus->setText(QString("Следующий скан завершён. Осталось: %1").arg(m_session.count()));
            m_lblStatus->setStyleSheet("color: #4caf50; font-weight: bold;");
            }, Qt::QueuedConnection);
        });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

void MainWindow::onChangeClicked()
{
    if (!m_facade->isAttached()) return;

    auto* item = m_resultsTable->currentItem();
    if (!item) return;

    const int row = item->row();
    auto* addrItem = m_resultsTable->item(row, 0);
    if (!addrItem) return;

    bool ok = false;
    const uintptr_t address = addrItem->text().toULongLong(&ok, 16);
    if (!ok) return;

    core::ScanValue value;
    if (!parseValueFromInput(value))
    {
        QMessageBox::warning(this, "Ошибка", "Не удалось разобрать значение для записи.");
        return;
    }

    if (m_facade->writeValue(address, value.m_type, value))
    {
        m_lblStatus->setText(QString("Записано по адресу 0x%1").arg(address, 0, 16));
        m_lblStatus->setStyleSheet("color: #4caf50; font-weight: bold;");
    }
    else
    {
        QMessageBox::warning(this, "Ошибка", "Не удалось записать значение по адресу.");
    }
}

void MainWindow::onDeleteClicked()
{
    auto selected = m_resultsTable->selectionModel()->selectedRows();
    if (selected.isEmpty()) return;

    for (const QModelIndex& idx : selected)
    {
        auto* addrItem = m_resultsTable->item(idx.row(), 0);
        if (!addrItem) continue;
        bool ok = false;
        uintptr_t addr = addrItem->text().toULongLong(&ok, 16);
        if (!ok) continue;

        auto& v = m_session.results;
        v.erase(std::remove_if(v.begin(), v.end(),
            [addr](const core::ScanResult& r) { return r.m_address == addr; }), v.end());
    }
    refreshResultsTable();
}

void MainWindow::refreshResultsTable()
{
    const auto type = m_session.type;
    const int shown = std::min<int>(m_session.results.size(), 5000);

    m_resultsTable->setRowCount(shown);
    for (int i = 0; i < shown; ++i)
    {
        const auto& r = m_session.results[i];

        auto* addr = new QTableWidgetItem(QString("0x%1").arg(r.m_address, 0, 16));
        auto* val = new QTableWidgetItem(formatValue(r, type));
        auto* prev = new QTableWidgetItem("-");
        auto* t = new QTableWidgetItem(typeToString(type));
        auto* region = new QTableWidgetItem("-");
        auto* status = new QTableWidgetItem(r.m_readable ? "OK" : "ERR");

        m_resultsTable->setItem(i, 0, addr);
        m_resultsTable->setItem(i, 1, val);
        m_resultsTable->setItem(i, 2, prev);
        m_resultsTable->setItem(i, 3, t);
        m_resultsTable->setItem(i, 4, region);
        m_resultsTable->setItem(i, 5, status);
    }

    if (m_session.results.size() > static_cast<size_t>(shown))
    {
        m_lblStatus->setText(QString("Показано %1 из %2 (остальные скрыты для производительности)")
            .arg(shown).arg(m_session.results.size()));
    }
}

void MainWindow::clearResults()
{
    m_session.clear();
    m_resultsTable->setRowCount(0);
}

void MainWindow::setBusy(bool busy)
{
    m_btnFirstScan->setEnabled(!busy);
    m_btnNextScan->setEnabled(!busy && m_hasFirstScan);
    m_progressBar->setVisible(busy);
    if (!busy)
    {
        m_progressBar->setValue(0);
        m_lblPercent->setText("");
    }
}

void MainWindow::onScanProgress(int percent, size_t found)
{
    m_progressBar->setValue(percent);
    m_lblPercent->setText(QString("%1% | найдено: %2").arg(percent).arg(found));
}