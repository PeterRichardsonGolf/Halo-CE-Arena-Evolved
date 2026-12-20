/* ae_console_secret_rules_test.c: the console lines kept out of Up's history */
#include <stdio.h>

#include "../game/ae_console_secret_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

int main(void)
{
	/* the commands that carry a password, however typed */
	CHECK(ae_console_secret_line("sv_password hunter2"));
	CHECK(ae_console_secret_line("SV_Password hunter2"));
	CHECK(ae_console_secret_line("  sv_password\thunter2"));
	CHECK(ae_console_secret_line("\tsv_password"));
	CHECK(ae_console_secret_line("(sv_password \"hunter2\")"));
	CHECK(ae_console_secret_line("rcon \"sv_kick 3\""));
	CHECK(ae_console_secret_line("RCON secret kick"));
	CHECK(ae_console_secret_line("rcon"));
	CHECK(ae_console_secret_line("sv_rcon_password abc"));
	CHECK(ae_console_secret_line("\"sv_password\" abc"));
	CHECK(ae_console_secret_line("later sv_password abc") && ae_console_secret_line("LATER\tsv_set server.web_password x"));
	CHECK(!ae_console_secret_line("later") && !ae_console_secret_line("later sv_status"));
	/* a setting that holds a secret, set by sv_set or config */
	CHECK(ae_console_secret_line("sv_set server.password hunter2"));
	CHECK(ae_console_secret_line("sv_set \"server.web_password\" hunter2"));
	CHECK(ae_console_secret_line("SV_SET Server.Web_Owner_Password x"));
	CHECK(ae_console_secret_line("sv_set server.publisher_key abcd"));
	CHECK(ae_console_secret_line("config network.events_token abc"));
	CHECK(ae_console_secret_line("config community.key abc"));
	CHECK(ae_console_secret_line("sv_set\tserver.alert_webhook https://example.invalid/x"));
	/* every other line is kept */
	CHECK(!ae_console_secret_line("sv_set server.name Test"));
	CHECK(!ae_console_secret_line("config display.fov 90"));
	CHECK(!ae_console_secret_line("sv_set"));
	CHECK(!ae_console_secret_line("sv_passwordx abc"));
	CHECK(!ae_console_secret_line("xrcon abc"));
	CHECK(!ae_console_secret_line("sv_kick 3"));
	CHECK(!ae_console_secret_line("say password"));
	CHECK(!ae_console_secret_line("map_name bloodgulch"));
	CHECK(!ae_console_secret_line(""));
	CHECK(!ae_console_secret_line("   "));
	CHECK(!ae_console_secret_line((char const *)0));
	if (failures)
		return 1;
	printf("ae_console_secret_rules_test: ok\n");
	return 0;
}
