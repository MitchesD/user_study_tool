#ifndef USER_STUDY_TOOL_PARTICIPANT_DIALOG_H
#define USER_STUDY_TOOL_PARTICIPANT_DIALOG_H

#include <src/Participant.h>

#include <QDialog>

class QComboBox;
class QDialogButtonBox;
class QSpinBox;

// Asks for participant gender and age and shows a freshly generated unique ID.
class ParticipantDialog : public QDialog {
    Q_OBJECT
public:
    explicit ParticipantDialog(QWidget *parent = nullptr);

    Participant participant() const;

    // "P" + date-time + random suffix, e.g. P20261210-213045-3fa9
    static QString generateId();

private:
    void updateOkButton();

    QString m_id;
    QComboBox *m_gender;
    QSpinBox *m_age;
    QDialogButtonBox *m_buttons;
};

#endif // USER_STUDY_TOOL_PARTICIPANT_DIALOG_H
