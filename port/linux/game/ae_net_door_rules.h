/*
AE_NET_DOOR_RULES.H

Which machines a host's door lets in by where they come from (pure, no engine includes; unit test:
port/linux/tests/ae_net_door_rules_test.c). Addresses are IPv4 in host byte order, as the host reads them.
*/

#ifndef __AE_NET_DOOR_RULES_H
#define __AE_NET_DOOR_RULES_H

#include <stdint.h>

/* whether an address is a local network's: this machine's (0, 127/8), the private ranges 10/8, 172.16/12 and
192.168/16, and link-local 169.254/16 */
int ae_net_door_address_is_local(uint32_t address);

/* whether a machine at this address is on a network of the host's own, where a game with a password takes a join as a
system link game does: a local network's, or 100.64/10's (internet play's peers, who reached the host through its
invite, and private networks such as Tailscale's). Any other address is the internet's */
int ae_net_door_address_joins_as_lan(uint32_t address);

/* whether a host refuses a machine that joins for the password: the game has one (has_password), the machine did not
prove it (proven: nonzero when it gave the right one, on a path that carries one) and it came from the internet
straight to the game's port, where a join request carries no password. A game without a password never refuses.
Where the machine came from: its connection's address, or, when that is a tunnel agent's (tunnel: every player of the
server comes from it), the real address the tunnel gives (real; 0 when it is not known, which counts as the
internet's) */
int ae_net_door_join_password_refused(uint32_t address, int tunnel, uint32_t real, int has_password, int proven);

/* whether a host refuses a machine of this network version (the word of its join request; 0: not told, taken) in a
game on an MCC map (mcc) or not: below the oldest version a game of that kind plays with (halo_port_limits.h) */
int ae_net_door_version_refused(unsigned int version, int mcc);

#endif /* __AE_NET_DOOR_RULES_H */
