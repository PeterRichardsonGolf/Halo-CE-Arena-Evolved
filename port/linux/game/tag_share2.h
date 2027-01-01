/*
TAG_SHARE2.H

Share v2 (tag_share2.c): a network game's share of the Tag Injector's
tags, told with its manifest, so that a client with a downloaded profile of
the same owner's profile downloads only the tags it has not got, and the
profile is made the share in place (port_tag_profiles.h's share v2).

The host makes the manifest as it makes the share (tag_multiplayer.c's
share_build: tag_share2_hosted) and sends it to a client before telling it
the share. A client with no downloaded profile of the manifest's id (or a
host of a build before it: no manifest) downloads the share whole, as
before, which is copied as a downloaded profile and given the owner's
identity (tag_share2_full_imported). One with such a profile asks the host
for the tags whose fingerprints it has not got; the host archives them
(their bundles whole, with the share's profile.toml and multiplayer or
campaign profile) for that client alone, and the client downloads that
archive as map sharing downloads a share (tag_multiplayer_share_file_for),
then makes its downloaded profile the share (tag_share2_downloaded). A
change of the settings alone downloads no tags.
*/

#ifndef __TAG_SHARE2_H
#define __TAG_SHARE2_H
#pragma once

#include "cseries.h"

/* what a client does of the host's share (tag_share2_client_plan) */
enum
{
	/* download it whole, as before */
	_tag_share2_full,
	/* nothing yet: the manifest, or the host's answer, is coming */
	_tag_share2_wait,
	/* download the delta (its hash and size given) */
	_tag_share2_delta,
	/* nothing: this machine has the share */
	_tag_share2_have
};

/* network.tag_share: whether this machine offers its tags to other machines and takes theirs (off: nothing is offered,
asked for or read, share v1 and v2 alike) */
boolean tag_share2_on(void);

/* a new game: nothing of the last one's host or clients */
void tag_share2_reset(void);

/* (the host) its share made, of this profile, with that hash and size
(none: NONE) */
void tag_share2_hosted(long profile, byte const *share_hash, unsigned long share_size);
/* (the host) each frame: a client's delta, built on a thread of its own,
offered to it when it is */
void tag_share2_update(void);
/* (the host) the manifest to a client, before the share is told it */
void tag_share2_manifest_send(long machine_index);
/* (the host) the file map sharing sends a client for the share: its delta,
while it waits for one; FALSE for the share itself */
boolean tag_share2_share_file_for(long machine_index, char *path, long path_size, unsigned long *size, byte *hash);

boolean tag_share2_handles_message(unsigned short const *message, unsigned short size);
void tag_share2_handle_message(long machine_index, unsigned short const *data, unsigned short size, boolean from_stream);

/* (a client) what to do of the host's share (its hash and id) */
short tag_share2_client_plan(byte const *share_hash, char const *share_id, byte *download_hash,
	unsigned long *download_size);
/* (a client) whether its ask for the tags it has not got is sent and not
answered yet, and when it was sent */
boolean tag_share2_client_asking(unsigned long *asked_at);
/* (a client) a share's archive downloaded: TRUE if it was the delta asked
for, the downloaded profile made the share */
boolean tag_share2_downloaded(byte const *hash, char const *share_id);
/* (a client) the share downloaded whole, copied as the downloaded profile:
given its owner's identity when the host told one */
void tag_share2_full_imported(long profile, byte const *share_hash, char const *share_id);

#endif
