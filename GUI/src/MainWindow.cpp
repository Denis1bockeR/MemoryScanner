#include <QApplication>
#include <QStyleFactory>
#include <QFontDatabase>
#include <QSpacerItem>

#include "MainWindow.h"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("BockerScanner v1.0");
    setMinimumSize(900, 700);
    setupStyles();
    setupUi();
}

MainWindow::~MainWindow() {}

void MainWindow::setupStyles()
{
    QString qss = R"(
        QMainWindow {
            background-color: #1e1e1e;
        }
        QWidget {
            font-family: "Segoe UI", sans-serif;
            font-size: 13px;
            color: #cccccc;
        }
        
        QGroupBox {
            background-color: #252526;
            border: 1px solid #3e3e42;
            border-radius: 6px;
            margin-top: 1.5ex;
            padding-top: 10px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 5px;
            left: 10px;
            color: #888888;
            font-weight: bold;
            text-transform: uppercase;
        }

        QLineEdit, QComboBox {
            background-color: #1e1e1e;
            border: 1px solid #3e3e42;
            border-radius: 4px;
            padding: 4px 8px;
            color: #ffffff;
            selection-background-color: #2e7d32;
        }
        QLineEdit:focus, QComboBox:focus {
            border: 1px solid #4caf50;
        }
        
        QPushButton {
            background-color: #333333;
            border: 1px solid #3e3e42;
            border-radius: 4px;
            padding: 6px 12px;
            color: #dddddd;
        }
        QPushButton:hover {
            background-color: #404040;
        }
        QPushButton:pressed {
            background-color: #2a2a2a;
        }

        QPushButton#btnAttach {
            background-color: #2e7d32;
            border: none;
            color: white;
        }
        QPushButton#btnAttach:hover { background-color: #388e3c; }

        QPushButton#btnFirstScan {
            background-color: #2e7d32;
            font-weight: bold;
            color: white;
            padding: 8px 20px;
        }
        QPushButton#btnNextScan {
            background-color: #1a3a5a; /* Синеватый оттенок */
            color: white;
            padding: 8px 20px;
        }

        QRadioButton {
            spacing: 5px;
        }
        QRadioButton::indicator {
            width: 14px;
            height: 14px;
        }
        QRadioButton::indicator:checked {
            background-color: #4caf50;
            border: 2px solid #4caf50;
            border-radius: 7px;
        }
        QRadioButton::indicator:unchecked {
            border: 2px solid #555;
            border-radius: 7px;
        }

        QTableWidget {
            background-color: #1e1e1e;
            alternate-background-color: #232323;
            border: none;
            gridline-color: #333333;
            selection-background-color: #2e7d32;
            selection-color: white;
        }
        QHeaderView::section {
            background-color: #252526;
            color: #888888;
            border: none;
            border-bottom: 1px solid #3e3e42;
            padding: 6px;
            font-weight: bold;
            text-transform: uppercase;
        }
        QTableCornerButton::section {
            background-color: #252526;
            border: none;
        }

        QStatusBar {
            background-color: #1e1e1e;
            border-top: 1px solid #3e3e42;
            color: #888888;
        }

        QProgressBar {
            border: 1px solid #3e3e42;
            border-radius: 4px;
            text-align: center;
            background-color: #1e1e1e;
            color: white;
            height: 16px;
        }
        QProgressBar::chunk {
            background-color: #4caf50;
            border-radius: 3px;
        }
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
    m_leProcess = new QLineEdit();
    m_leProcess->setFixedWidth(150);
    layout->addWidget(m_leProcess);

    layout->addWidget(new QLabel("PID:"));
    m_lblPid = new QLabel();
    m_lblPid->setStyleSheet("color: #4caf50; font-weight: bold;");
    layout->addWidget(m_lblPid);

    QPushButton* btnAttach = new QPushButton("Прикрепиться");
    btnAttach->setObjectName("btnAttach");
    layout->addWidget(btnAttach);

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
    m_leValue->setFixedWidth(120);
    layout->addWidget(m_leValue);

    layout->addWidget(new QLabel("Тип:"));
    m_cbType = new QComboBox();
    m_cbType->addItems({ "int8", "int16", "int32", "int64", "float", "double", "string", "bytes"});
    m_cbType->setFixedWidth(80);
    layout->addWidget(m_cbType);

    layout->addStretch();

    m_btnFirstScan = new QPushButton("Первый скан");
    m_btnFirstScan->setObjectName("btnFirstScan");
    m_btnFirstScan->setIcon(QIcon());
    layout->addWidget(m_btnFirstScan);

    m_btnNextScan = new QPushButton("Следующий скан");
    m_btnNextScan->setObjectName("btnNextScan");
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

    QPushButton* btnDelete = new QPushButton("Удалить");
    btnDelete->setStyleSheet("background-color: #b71c1c; color: white; border: none;");

    layout->addWidget(new QPushButton("Закрепить"));
    layout->addWidget(btnChange);
    layout->addWidget(btnDelete);

    return container;
}