#ifndef ACCESSPROMPT_H
#define ACCESSPROMPT_H

#include <string>

/**
 * @brief `cz-settings --account-access <app id>`: asks the user whether an app may use the
 *        Internet accounts (run by SVAccounts::requestAccess()), and saves the answer.
 *
 * A dialog of its own (not over a window): "“Calendar” would like to access your Internet
 * accounts." Don't Allow / Allow. Closing it answers nothing (the app asks again next time).
 * One at a time: a second one waits for the first one, and isn't shown if it answered for its app.
 *
 * @return The exit status: 0 allowed, 1 not (or not answered), 2 bad arguments.
 */
int RunAccessPrompt(const std::string &appId) noexcept;

#endif // ACCESSPROMPT_H
