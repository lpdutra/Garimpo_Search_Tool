#pragma once

#include "Export.h"
#include "Storage.h"
#include "ShortcutMap.h"
#include "Syntax.h"

#include <QHash>
#include <QMainWindow>

#include <vector>

class HighlightDelegate;
class PreviewView;
class QComboBox;
class QLabel;
class QLineEdit;
class QListView;
class QSplitter;
class QStackedWidget;
class QTabBar;
class QAction;
class QToolButton;
class ResultsModel;
class SearchForm;
class SearchTab;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow();
    ~MainWindow() override;

    void openDocuments(const QStringList &paths);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void buildMenus();
    QWidget *buildResultsArea();
    QWidget *buildWelcome();
    void updateWelcome();

    // Searching
    void search();
    void searchAgain(SearchTab *tab = nullptr);
    void stop();
    bool validate(const garimpo::SearchQuery &query, bool requirePattern);
    void rememberForm(bool includeReplacement);

    // Tabs
    SearchTab *currentTab() const;
    void addTab(SearchTab *tab);
    void closeTab(int index);
    void closeOtherTabs(int index);
    void renameTab(int index);
    void showTab(int index);
    void updateTabTitle(SearchTab *tab);
    int indexOf(SearchTab *tab) const;
    void showTabMenu(const QPoint &position);

    // Results and preview
    void selectRow(int row);
    void updatePreview();
    void openSelection();
    void showResultMenu(const QPoint &position);
    void stepMatch(int step);
    void stepFile(int step);
    void updateStatus();
    void highlightPreviewNow();
    /// The language a file is colored with: the one chosen for it, or its extension's.
    const garimpo::SyntaxLanguage *languageFor(const garimpo::FileResult &file) const;
    void chooseLanguage();
    /// Shows the current file again, e.g. after its language or the syntax settings changed.
    void reloadPreview();
    void showSlowSyntaxNotice(qint64 fileSize, qint64 milliseconds);

    // Files
    void openResults();
    void saveResults(bool saveAs);
    void exportResults(garimpo::ExportFormat format);
    void printResults();
    void saveSession();
    void restoreSession();

    // Replace
    void replace();
    void undoLastReplace();

    void showSettings();
    void saveHistory();

    garimpo::History m_history;
    ShortcutMap m_shortcuts;
    std::vector<SearchTab *> m_tabs;

    SearchForm *m_form;
    QStackedWidget *m_stack;
    QTabBar *m_tabBar;
    QLineEdit *m_filter;
    QComboBox *m_sort;
    QListView *m_list;
    ResultsModel *m_model;
    HighlightDelegate *m_delegate;
    QSplitter *m_splitter;
    QLabel *m_previewTitle;
    QLabel *m_previewInfo;
    PreviewView *m_preview;
    QToolButton *m_highlightButton;
    QWidget *m_syntaxNotice;
    QLabel *m_syntaxNoticeText;
    const garimpo::SyntaxLanguage *m_previewLanguage = nullptr;
    QToolButton *m_languageButton;
    /// Languages chosen in the preview for files whose extension misleads, by path; empty is plain text.
    /// Kept until the app quits.
    QHash<QString, QString> m_languageOverrides;
    QLabel *m_status;
    QLabel *m_welcome;
    quint64 m_previewGeneration = 0;

    QAction *m_openInEditor = nullptr;
    QAction *m_openWithDefaultApp = nullptr;
    QAction *m_showInFileManager = nullptr;
    QAction *m_copyPath = nullptr;
    QAction *m_copyName = nullptr;
    QAction *m_copyFolder = nullptr;
    QAction *m_copyLine = nullptr;
    QAction *m_removeFromResults = nullptr;
};
