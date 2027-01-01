# Arena Evolved, OpenCE and ChupathingyCE

Back to the [README](../README.md).

- [OpenCE](https://github.com/OpenCommunityEdition/OpenCE) is where the port is
  made. Arena Evolved merges its releases: it is on OpenCE build-387 and
  ChupathingyCE 0.8.0b. Arena Evolved is AGPL-3.0-or-later from its merge of
  OpenCE build-237, as OpenCE is; ChupathingyCE's code from its 0.8.0 is
  GPL-3.0-or-later, which the GPL lets it combine with an AGPL work (README,
  "Licence").
- [ChupathingyCE](https://github.com/ChupathingyCE/chupathingyce), a community
  build of OpenCE, is the base Arena Evolved grew from: its online games,
  Custom Edition and HaloMD map support and fixes come with it, and their
  documentation in this repository is theirs.
- Fixes to the shared game code are offered back upstream.
- Online, Arena Evolved 1.0.0-rc14 and later is network version 46: it plays with OpenCE builds on 43 to 46, both ways.
  Its hosts announce 44, so that players on 44 and 45 can join, and it joins an address as a 44 game
  (`network.advertise_version` changes what a host announces). MCC maps need at least 44. Arena Evolved 0.9.0-beta to
  1.0.0-rc13.1 was network version 44, or 45 to join. Arena Evolved 0.5.0 to 0.7.4 was network version 39, which
  played with OpenCE build-282 to build-333. Arena Evolved 0.7.5 to 0.8.2 was network version 41, which played with the
  OpenCE builds on 41 from build-334. OpenCE's other builds before build-355 were not joined.
- Before that, Arena Evolved was network version 38 (0.3.9 to 0.4.3; 32 from 0.3.5 to
  0.3.8): it plays with OpenCE builds on network 38 (build-268 onward, until
  OpenCE changes its network version), both ways, and joins only games
  hosted on version 38 (an older host is refused: the host
  needs to update). Arena Evolved 0.3.5 to 0.3.8, OpenCE build-244 to
  build-256 and ChupathingyCE 0.8.0e and older (32) don't play with 0.3.9:
  their players are told which side needs to update. ChupathingyCE 0.8.0f
  plays with 0.3.9 both ways (by Delta, each game by its host's number). From
  0.3.9 Arena Evolved's Delta wire is its own, `chupa-38z`, with a range from
  `chupa-32a` (`port/linux/src/ae_delta_wire.h`); 0.3.6 to 0.3.8 were on ChupathingyCE
  0.8's `chupa-32a` (and played with it both ways), 0.3.5 on `ae-32a`.
  Arena Evolved 0.3.0-beta to 0.3.4-beta, OpenCE build-206 to build-237 and
  ChupathingyCE 0.7.5 (29), and OpenCE build-242 (31), played with 0.3.5 to
  0.3.8 neither. 0.3.0-beta to 0.3.4-beta
  (29) play with OpenCE build-206 to build-237; 0.2.3-beta to 0.2.5-beta
  (28) with OpenCE build-201 to build-205. A game on a Custom Edition map is named by the
  map's own name, as OpenCE names it, its version the map's hash, so OpenCE
  and ChupathingyCE players with the map join it too; players without it
  download it from the game's players when the host shares maps (OpenCE's
  map sharing, Server Setup > MAP SHARING; port/linux/README.md, "Map
  sharing"), or, if they say yes, from the community map repository
  (ChupathingyCE's map downloads, Settings > Network > MAP DOWNLOADS).

