#ifndef USER_STUDY_TOOL_THEME_H
#define USER_STUDY_TOOL_THEME_H

// Light and dark colour schemes for the whole application. The choice is
// remembered between runs.
namespace Theme {

// Applies the scheme to every window and stores it as the new preference.
void setDark(bool dark);

// The stored preference; light if none was saved yet.
bool savedIsDark();

}

#endif // USER_STUDY_TOOL_THEME_H
