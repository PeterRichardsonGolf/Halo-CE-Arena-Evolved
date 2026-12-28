/*
AE_NET_KINDS.H

Arena Evolved's distributed message kinds on the wire to and from a machine of a network version before 46
(ae_net_kinds.c).
*/

#ifndef __AE_NET_KINDS_H
#define __AE_NET_KINDS_H

/* Arena Evolved's kinds (network_distributed.h), and where a machine before network version 46 numbers them */
#define AE_NET_KINDS_FIRST 200
#define AE_NET_KINDS_LAST 220
#define AE_NET_KINDS_LEGACY_FIRST 108
#define AE_NET_KINDS_LEGACY_LAST (AE_NET_KINDS_LEGACY_FIRST + AE_NET_KINDS_LAST - AE_NET_KINDS_FIRST)
/* the first network version whose Arena Evolved builds number their kinds from AE_NET_KINDS_FIRST */
#define AE_NET_KINDS_VERSION 46

/* a kind as it goes to a machine (legacy: one before AE_NET_KINDS_VERSION), and as it comes from one */
static inline unsigned char ae_net_kind_out(unsigned char kind, int legacy)
{
	if (legacy && kind >= AE_NET_KINDS_FIRST && kind <= AE_NET_KINDS_LAST)
		return (unsigned char)(kind - AE_NET_KINDS_FIRST + AE_NET_KINDS_LEGACY_FIRST);
	/* (OpenCE's own kinds in those numbers, its lobby's 108 to 112 and the shield look's 113: such a machine would read
	them as Arena Evolved's, so they go to it as kind 0, which every build drops) */
	if (legacy && kind >= AE_NET_KINDS_LEGACY_FIRST && kind <= AE_NET_KINDS_LEGACY_LAST)
		return 0;
	return kind;
}

static inline unsigned char ae_net_kind_in(unsigned char kind, int legacy)
{
	if (legacy && kind >= AE_NET_KINDS_LEGACY_FIRST && kind <= AE_NET_KINDS_LEGACY_LAST)
		return (unsigned char)(kind - AE_NET_KINDS_LEGACY_FIRST + AE_NET_KINDS_FIRST);
	return kind;
}
/* whether a machine said a version before AE_NET_KINDS_VERSION: the host, to a client (machine_index NONE, or a
replay recorded before it while one plays), else the client machine at machine_index, to the host */
int ae_net_kinds_legacy(long machine_index);
/* a distributed message (its header's transport type 2) given its kind as the machine (legacy) numbers it, in place */
void ae_net_kinds_message_out(void *message, unsigned short size, int legacy);
/* a distributed message from a machine as this build numbers it: the message itself, or a copy in buffer with its
kind moved */
void const *ae_net_kinds_message_in(long machine_index, void const *message, unsigned short size, void *buffer,
	unsigned long buffer_size);
/* while a replay plays its messages: whether its build numbered the kinds as one before AE_NET_KINDS_VERSION (-1:
no replay playing) */
void ae_net_kinds_replay(int legacy);

#endif
