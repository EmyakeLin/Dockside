#pragma once
#include "paint.h"
namespace bz {
class Desk final : public QWidget {
  public:
    Desk(bool preview = false);
    void discover();
    void paintTheme();
    void sync();
    void apply(Json server);
    void pick(Str id);
    void send();
    void setNarrow(bool);
    void openBook();
    void requestNew();
    void selectFolder(Str path);
    void threadList();
    Chat* current = nullptr;
    Composer* input;
    QFrame *compose, *rail;
    QScrollArea* feed;
    Button *submit, *model, *effort, *recent, *newChat, *accountBtn, *theme, *mode, *location, *railBtn,
        *settings;
    QHash<Str, Chat*> chats;
    QList<Account> pool;
    QHash<Str, Json> source;
    bool sample = false;
    Str masterPath;
#ifdef BOZHOU_CHECKS
    void userTest();
    int film(Str target);
#endif
  protected:
    void resizeEvent(QResizeEvent*) override;
    void closeEvent(QCloseEvent*) override;
    bool eventFilter(QObject*, QEvent*) override;
    bool nativeEvent(const QByteArray&, void*, qintptr*) override;

  private:
    QFrame *main, *head, *ask;
    QLineEdit* search;
    Button *collapse, *retry, *rightInfo, *inbox, *maxBtn, *attach;
    QLabel *title, *status, *message, *promptTitle, *historyCaption, *counter, *brand, *logotype;
    QVBoxLayout *historyList, *stack, *promptBox;
    QScrollArea* scroll;
    QHBoxLayout* controls;
    QVBoxLayout* hub;
    QWidget* center;
    Panorama* art;
    QTimer debounce;
    QSettings prefs;
    QHash<Str, Str> drafts;
    QList<QWidget*> cards;
    QList<Body*> texts;
    QList<Button*> actions;
    QPointer<QProcess> lookup;
    Str lastListing, lastQuestion, showing, warning;
    bool userNarrow = false, sticky = true, modelRequested = false;
    int limit = 65;
    void build();
    void railContent();
    void panelContent();
    void cite(Button*, int);
    void reference(QStringList);
    void connectSeat(Account a, Str folder);
    void refreshMessages();
    void refreshQuestion();
    void clearCards();
    void actionsMenu();
    void accountMenu();
    void modelMenu();
    void effortMenu();
    void themeMenu();
    void folderMenu();
    void syncEditor();
    void notice(Str);
    void saveDraft();
    void latch();
    Str key() const;
    bool activeAny() const;
    void selectionMenu();
    void openHistory(Str id);
    void updateHead();
    void toggle();
};
} // namespace bz
