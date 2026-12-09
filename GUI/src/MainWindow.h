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

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private:
    void setupUi();
    void setupStyles();

    QWidget* createTargetProcessGroup();
    QWidget* createSearchGroup();
    QWidget* createResultsGroup();
    QWidget* createFooterGroup();

    QTableWidget* m_resultsTable;

    QLabel* m_lblStatus;
    QLabel* m_lblPercent;
    QProgressBar* m_progressBar;

    QLineEdit* m_leProcess;
    QLabel* m_lblPid;

    QLabel* m_lblRegion;

    QLineEdit* m_leValue;
    QComboBox* m_cbType;

    QPushButton* m_btnFirstScan;
    QPushButton* m_btnNextScan;
};

#endif