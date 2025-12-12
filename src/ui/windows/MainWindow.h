#pragma once

#include <QMainWindow>
#include <QListWidgetItem>
#include <QStackedWidget>
#include <QLineEdit>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include "../widgets/EntryDetailWidget.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onSyncClicked();
    void onAddItemClicked();
    void refreshList();
    void onEntrySelected(QListWidgetItem *item);
    void onSearchTextChanged(const QString &text);

private:
    void setupUi();
    void setupSidebar();
    
    QListWidget *m_entryList;
    QLineEdit *m_searchBar;
    QStackedWidget *m_centralStack;
    UI::Widgets::EntryDetailWidget *m_detailWidget;
    
    // Sync UI

    QPushButton *m_syncBtn;
    QLabel *m_syncStatusLabel;
    QProgressBar *m_syncProgressBar;
};
