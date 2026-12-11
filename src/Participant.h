#ifndef USER_STUDY_TOOL_PARTICIPANT_H
#define USER_STUDY_TOOL_PARTICIPANT_H

#include <QString>

struct Participant {
    QString id;
    QString gender;
    int age = 0;
};

#endif // USER_STUDY_TOOL_PARTICIPANT_H
