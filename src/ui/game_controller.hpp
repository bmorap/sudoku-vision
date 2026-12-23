#pragma once

#include "application.hpp"
#include "board_model.hpp"

#include <QObject>
#include <QTimer>

// Receives what the player does on screen and asks Application for it.
//
// Every operation ends in updateView(), so the screen always shows
// the real game. The selected cell and the notes mode live here
// because they belong to the screen, not to the game.
class GameController : public QObject {
    Q_OBJECT

    Q_PROPERTY(BoardModel* board READ board CONSTANT)

    Q_PROPERTY(bool playing READ playing NOTIFY gameChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY gameChanged)
    Q_PROPERTY(bool canContinue READ canContinue NOTIFY gameChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY gameChanged)
    Q_PROPERTY(bool difficultyCompleted READ difficultyCompleted
               NOTIFY gameChanged)
    Q_PROPERTY(int difficulty READ difficulty NOTIFY gameChanged)

    Q_PROPERTY(qint64 elapsedSeconds READ elapsedSeconds
               NOTIFY timeChanged)

    Q_PROPERTY(int selected READ selected WRITE setSelected
               NOTIFY selectedChanged)
    Q_PROPERTY(bool notesMode READ notesMode WRITE setNotesMode
               NOTIFY notesModeChanged)

public:
    static constexpr int NONE = -1;

    // Application must live longer than the controller.
    explicit GameController(
        Application& application,
        QObject* parent = nullptr
    );

    // Data for the screen
    BoardModel* board();

    bool playing() const;
    bool finished() const;
    bool canContinue() const;       // There is a paused game
    bool canUndo() const;
    bool difficultyCompleted() const;
    int difficulty() const;         // 0 to 3, or NONE
    qint64 elapsedSeconds() const;

    int selected() const;           // 0 to 80, or NONE
    void setSelected(int index);

    bool notesMode() const;
    void setNotesMode(bool enabled);

    // Actions that QML can call
    Q_INVOKABLE bool newGame(int difficulty);
    Q_INVOKABLE void resume();
    Q_INVOKABLE void returnToMenu();
    Q_INVOKABLE void enterDigit(int digit);
    Q_INVOKABLE void erase();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void moveSelection(int rows, int columns);

signals:
    void gameChanged();
    void timeChanged();
    void selectedChanged();
    void notesModeChanged();

private:
    Application& application_;
    BoardModel board_;

    QTimer clock_;
    qint64 shownSeconds_ = 0;

    int selected_ = NONE;
    bool notesMode_ = false;

    bool hasState(SessionState state) const;
    void updateView();
    void updateTime();
};