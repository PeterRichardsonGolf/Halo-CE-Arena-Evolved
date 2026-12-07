/*
AE_CONSOLE_SECRET_RULES.H

Which console lines carry a password, so that the console keeps them out of the lines it remembers for the Up key
(pure, no engine includes; unit test: port/linux/tests/ae_console_secret_rules_test.c). A line carries one when its
command is rcon, sv_password or sv_rcon_password, or it sets a setting that holds a secret (sv_set or config, with the
setting's name: ae_secret_settings.h), however it is typed: in any case, with a tab or quotes between the words, in
parentheses. The web admin page's console (port/assets/server_ui/app.js, lineHasSecret) follows the same rule.
*/

#ifndef __AE_CONSOLE_SECRET_RULES_H
#define __AE_CONSOLE_SECRET_RULES_H

/* whether the console line carries a password: 1, or 0 for any other line (and for none) */
int ae_console_secret_line(char const *line);

#endif /* __AE_CONSOLE_SECRET_RULES_H */
