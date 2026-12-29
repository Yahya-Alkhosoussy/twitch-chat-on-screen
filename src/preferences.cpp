#include "../include/mainwindow.h"
#include "../include/preferences.h"
#include "ui_preferences.h"
#include <QSettings>

preferences::preferences(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::preferences)
{
    ui->setupUi(this);


    QSettings settings;
    int size = settings.value("preferences/fontSize", 14).toInt();
    int messageLifeTime = settings.value("preferences/messageLifeTime", QVariant::fromValue(messageLifeTime)).toInt();
    
    QString color = settings.value("preferences/textColor", QColor(QString("White"))).toString();
    QString importantColor = settings.value("preferences/importantColor", QColor(QString("White"))).toString();
    QString modActionColor = settings.value("Preferences/modActionColor", QColor(QString("Red"))).toString();

    bool transparent = settings.value("preferences/transparentBackground", true).toBool();
    
    
    int rValue = settings.value("preferences/rValue", 0).toInt();
    int gValue = settings.value("preferences/gValue", 0).toInt();
    int bValue = settings.value("preferences/bValue", 0).toInt();
    int aValue = settings.value("preferences/aValue", 80).toInt();

    int importantRValue = settings.value("preferences/importantRValue", 0).toInt();
    int importantGValue = settings.value("preferences/importantGValue", 0).toInt();
    int importantBValue = settings.value("preferences/importantBValue", 0).toInt();
    int importantAValue = settings.value("preferences/importantAValue", 0).toInt();

    int modActionRValue = settings.value("preferences/modActionRValue", 0).toInt();
    int modActionGValue = settings.value("preferences/modActionGValue", 0).toInt();
    int modActionBValue = settings.value("preferences/modActionBValue", 0).toInt();
    int modActionAValue = settings.value("preferences/modActionAValue", 0).toInt();

    int audioValue = settings.value("preferences/audioValue", 50).toInt();
    bool interactible = settings.value("preferences/interactible", false).toBool();

    ui->fontSizeSpinBox->setValue(size);
    ui->messageLifetimeSpinBox->setValue(messageLifeTime);
    ui->transparentCheckBox->setChecked(transparent);

    ui->colourComboBox->setCurrentText(color);
    ui->importantColourComboBox->setCurrentText(importantColor);
    ui->modActionColourComboBox->setCurrentText(modActionColor);
    
    ui->rSpinBox->setValue(rValue);
    ui->gSpinBox->setValue(gValue);
    ui->bSpinBox->setValue(bValue);
    ui->aSpinBox->setValue(aValue);
    
    ui->importantRSpinBox->setValue(importantRValue);
    ui->importantGSpinBox->setValue(importantGValue);
    ui->importantBSpinBox->setValue(importantBValue);
    ui->importantASpinBox->setValue(importantAValue);

    ui->modActionRSpinBox->setValue(modActionRValue);
    ui->modActionGSpinBox->setValue(modActionGValue);
    ui->modActionBSpinBox->setValue(modActionBValue);
    ui->modActionASpinBox->setValue(modActionAValue);
    
    ui->volumeSpinBox->setValue(audioValue);
    ui->interactivityCheckBox->setChecked(interactible);
    connect(ui->volumeSlider, &QSlider::valueChanged, ui->volumeSpinBox, &QSpinBox::setValue);
    connect(ui->testButton, &QPushButton::pressed, this, &preferences::playPreview);
    connect(ui->previewButton, &QPushButton::pressed, this, &preferences::previewMessage);
    connect(ui->importantPreviewButton, &QPushButton::pressed, this, &preferences::previewImportantMessage);
    connect(ui->modActionPreviewButton, &QPushButton::pressed, this, &preferences::previewModActionMessage);
}

preferences::~preferences()
{
    delete ui;
}

bool preferences::getTransparency() {
    return ui->transparentCheckBox->isChecked();
}

QColor preferences::getTextColour() {
    return QColor(ui->colourComboBox->currentText());
}

QColor preferences::getImportantColour() {
    return QColor(ui->importantColourComboBox->currentText());
}

QColor preferences::getModActionColour() {
    return QColor(ui->modActionColourComboBox->currentText());
}

int preferences::getFontSize() {
    return ui->fontSizeSpinBox->value();
}

int preferences::getLifeTime() {
    return ui->messageLifetimeSpinBox->value();
}

int preferences::getRValue() {
    return ui->rSpinBox->value();
}

int preferences::getGValue() {
    return ui->gSpinBox->value();
}

int preferences::getBValue() {
    return ui->bSpinBox->value();
}

int preferences::getAValue() {
    return ui->aSpinBox->value();
}

int preferences::getImportantRValue() {
    return ui->importantRSpinBox->value();
}

int preferences::getImportantGValue() {
    return ui->importantGSpinBox->value();
}

int preferences::getImportantBValue() {
    return ui->importantBSpinBox->value();
}

int preferences::getImportantAValue() {
    return ui->importantASpinBox->value();
}

int preferences::getModActionRValue() {
    return ui->modActionRSpinBox->value();
}

int preferences::getModActionGValue() {
    return ui->modActionGSpinBox->value();
}

int preferences::getModActionBValue() {
    return ui->modActionBSpinBox->value();
}

int preferences::getModActionAValue() {
    return ui->modActionASpinBox->value();
}

int preferences::getAudioValue() {
    return ui->volumeSpinBox->value();
}

QString preferences::getColourName() {
    return ui->colourComboBox->currentText();
}

QString preferences::getImportantColourName() {
    return ui->importantColourComboBox->currentText();
}

QString preferences::getModActionColourName() {
    return ui->modActionColourComboBox->currentText();
}

bool preferences::getInteractible() {
    return ui->interactivityCheckBox->isChecked();
}

void preferences::playPreview() {
    MainWindow* mw = qobject_cast<MainWindow*>(parentWidget());
    if (!mw) {
        qWarning("Unable to test audio from settings");
        return;
    }
    mw->playNotificationSound(getAudioValue());
}

void preferences::previewMessage() {
    MainWindow* mw = qobject_cast<MainWindow*>(parentWidget());
    if (!mw) {
        qWarning("Unable to test message from settings");
        return;
    }
    mw->previewMessage(MESSAGE_TYPES::STANDARD, getRValue(), getGValue(), getBValue(), getAValue(), getColourName());
}

void preferences::previewImportantMessage() {
    MainWindow* mw = qobject_cast<MainWindow*>(parentWidget());
    if (!mw) {
        qWarning("Unable to test message from settings");
        return;
    }
    mw->previewMessage(MESSAGE_TYPES::IMPORTANT, getImportantRValue(), getImportantGValue(), getImportantBValue(), getImportantAValue(), getImportantColourName());
}

void preferences::previewModActionMessage() {
    MainWindow* mw = qobject_cast<MainWindow*>(parentWidget());
    if (!mw) {
        qWarning("Unable to test message from settings");
        return;
    }
    mw->previewMessage(MESSAGE_TYPES::MOD, getModActionRValue(), getModActionGValue(), getModActionBValue(), getModActionAValue(), getModActionColourName());
}
