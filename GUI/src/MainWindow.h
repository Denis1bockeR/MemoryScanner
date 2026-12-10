#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QRadioButton>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QStatusBar>
#include <QProgressBar>

#include <memory>

#include "facade/ScanFacade.h"
#include "session/ScanSession.h"
#include "scanner/ScanValue.hpp"
#include "defines.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onAttachClicked();
    void onFirstScanClicked();
    void onNextScanClicked();
    void onChangeClicked();
    void onDeleteClicked();

private:
    void setupUi();
    void setupStyles();

    QWidget* createTargetProcessGroup();
    QWidget* createSearchGroup();
    QWidget* createResultsGroup();
    QWidget* createFooterGroup();

    void setProcess();
    void refreshProcessList();
    void refreshResultsTable();
    void clearResults();
    void setBusy(bool busy);

    void onScanProgress(int percent, size_t found);

    // helpers
    core::ValueType currentValueType() const;
    bool parseValueFromInput(core::ScanValue& out) const;
    QString formatValue(const core::ScanResult& r, core::ValueType type) const;
    QString typeToString(core::ValueType t) const;

    QTableWidget* m_resultsTable = nullptr;

    QLabel* m_lblStatus = nullptr;
    QLabel* m_lblPercent = nullptr;
    QProgressBar* m_progressBar = nullptr;

    QComboBox* m_cbProcess = nullptr;
    QLabel* m_lblPid = nullptr;

    QLabel* m_lblRegion = nullptr;

    QLineEdit* m_leValue = nullptr;
    QComboBox* m_cbType = nullptr;

    QPushButton* m_btnFirstScan = nullptr;
    QPushButton* m_btnNextScan = nullptr;

    std::unique_ptr<core::ScanFacade> m_facade;
    core::ScanSession m_session;
    bool m_hasFirstScan = false;

    QMetaObject::Connection m_progressConn;
};

#endif