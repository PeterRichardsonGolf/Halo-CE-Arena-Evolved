/*
AE_NET_EXTENSIONS.H

Capabilities a machine tells another by name (ae_net_extensions_rules.h has the bytes), over game packet 255 of a
machine's stream. The host announces its own to each client machine that joins, marking those its game requires;
a client answers with its own. A game that requires a capability keeps out a machine without it, with a notice. A host
requires AE_NETEXT_AE_ARENA_EVOLVED at this build's generation of the machines that carry the AE mark (and no other
machine), so an older Arena Evolved is kept out; the exchange shows in the log and in `netext status`. The machine-name marks and rejection codes of ae_silent_rules.h stay the join's own gates; a machine
that tells this capability also carries the AE mark in its name (ae_net_extensions.c logs it when they disagree).

A stock OpenCE machine logs the packet as one of an unknown type and keeps the connection (nothing it sends or
expects changes), so it never answers; a game that requires nothing removes no one.
*/

#ifndef __AE_NET_EXTENSIONS_H
#define __AE_NET_EXTENSIONS_H

#define AE_NETEXT_AE_ARENA_EVOLVED "ae.arena_evolved"
/* the version of ae.arena_evolved this build tells: Arena Evolved's own generation between Arena Evolved machines. 1 is every
build up to 1.0.0-rc10; 2 is the Content Evolved merge's (new variant layout, rules and wire additions), which refuses and is
refused by a machine that tells 1: a host requires 2 of the Arena Evolved machines that join it (ae_net_extensions_host_machine),
a client leaves a host that tells 1 (ae_net_extensions_client_handle). Machines that are not Arena Evolved never tell it, and
join as before */
#define AE_NETEXT_GENERATION 2
/* the variant layout of the Content Evolved merge: SENSOR RANGE in the variant's flags word, riding at bit 6 */
#define AE_NETEXT_VARIANT_LAYOUT "ae.variant_layout"

/* game packet 255 holds two systems' messages, one format (magic "SLXT"): Arena Evolved's, which tell ae.* capabilities or
its Firefight rules, and Content Evolved's (network_extensions.c). These take the packet (its bytes after the message
header, the type byte included) and hand it to the one it is: from a client machine to the host, or from the host to a client */
void ae_net_extensions_packet_from_client(long machine_index, void const *data, long size);
void ae_net_extensions_packet_from_host(void const *data, long size);
/* whether the machine (by the host's index) is an Arena Evolved: its name's mark, or its answer */
boolean ae_net_extensions_machine_is_ae(long machine_index);

/* the host, each frame for each client machine of its server (ae_silent_host_machine): the machine announced to
when it has joined, forgotten when it leaves, and removed with a notice when the game requires what it has not */
void ae_net_extensions_host_machine(long machine_index, boolean remote_joined);
/* the host: a client's answer (a packet of type 255: its bytes after the message header, the type byte included) */
void ae_net_extensions_host_handle(long machine_index, void const *data, long size);
/* the client: a game joined, its host's capabilities not known until it announces them */
void ae_net_extensions_client_reset(void);
/* the client: the host's announcement, kept and answered */
void ae_net_extensions_client_handle(void const *data, long size);
/* the host, each frame for each client machine (ae_silent_host_machine): in a Firefight game, its rules sent to a machine that
has Arena Evolved when they are new to it or changed, and again once a game has ended and the lobby is back */
void ae_net_extensions_host_firefight(long machine_index, boolean remote_joined, boolean firefight_game);
/* the host: whether the machine told it the capability at that version or later; the client: whether the host did */
boolean ae_net_extensions_agreed(long machine_index, char const *key, unsigned short version);
boolean ae_net_extensions_host_has(char const *key, unsigned short version);
/* the client: whether the host is an Arena Evolved of before the variant layout (it told ae.arena_evolved and not
ae.variant_layout 2): its variant has SENSOR RANGE in bits 6-7 of the universal flags */
boolean ae_net_extensions_host_older_variant_layout(void);
/* whether the distributed messages 168 to 172 may go to the machine (by the host's index): it is an Arena Evolved of generation 2 or later.
The client's side: whether the host is one (it announced ae.arena_evolved at 2 or later) */
boolean ae_net_extensions_wire_additions_to(long machine_index);
boolean ae_net_extensions_wire_additions_to_host(void);
/* `netext status`: lines of text, the count (at most `maximum`) */
#define AE_NET_EXTENSIONS_STATUS_LINE 200
long ae_net_extensions_status(char (*lines)[AE_NET_EXTENSIONS_STATUS_LINE], long maximum);

#endif
