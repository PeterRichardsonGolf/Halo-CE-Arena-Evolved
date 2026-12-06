/*
AE_REPLAY_BUDGET.H

The replays folder's disk budget, on Content Evolved's recorder (network_replay.c includes ae_replay_budget.inc). Before a
recording starts the oldest recordings that are not KEPT go until the folder is under network.replays_budget_mb and holds at
most network.replays_kept (with the new one); a recording does not start with under AE_REPLAY_DISK_RESERVE_MB free; one being
written stops, its file closed whole, at the reserve or at the budget.

A KEPT recording has a marker file beside it, "<name>.keep" (ae_replay_keep_marker): it is neither counted nor removed by the
caps, and deleting the recording takes the marker with it. The marker is a file of its own so that the recording's header,
which is the recorder's, stays as it writes it.
*/

#ifndef AE_REPLAY_BUDGET_H
#define AE_REPLAY_BUDGET_H

/* whether the recording of that name (a file of the replays folder) is KEPT */
int network_replay_kept(char const *name);
/* mark (on) or unmark the recording KEPT; 1 if the marker is as asked, 0 if it could not be made or the name is not a recording's */
int network_replay_keep(char const *name, int on);

#endif
