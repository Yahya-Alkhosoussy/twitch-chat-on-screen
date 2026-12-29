#ifndef PREFERENCES_H
#define PREFERENCES_H

#include <QDialog>

namespace Ui {
class preferences;
}

class preferences : public QDialog
{
    Q_OBJECT

public:
    explicit preferences(QWidget *parent = nullptr);
    ~preferences();

    bool getTransparency();
    QColor getTextColour();
    QColor getImportantColour();
    QColor getModActionColour();
    int getFontSize();
    int getLifeTime();

    // normal text
    int getRValue();
    int getGValue();
    int getBValue();
    int getAValue();

    // important text
    int getImportantRValue();
    int getImportantGValue();
    int getImportantBValue();
    int getImportantAValue();

    // mod action text
    int getModActionRValue();
    int getModActionGValue();
    int getModActionBValue();
    int getModActionAValue();

    int getAudioValue();

    QString getColourName();
    QString getImportantColourName();
    QString getModActionColourName();
    bool getInteractible();
    void playPreview();
    void previewMessage();
    void previewImportantMessage();
    void previewModActionMessage();

private:
    Ui::preferences *ui;
};

#endif // PREFERENCES_H
