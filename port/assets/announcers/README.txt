ANNOUNCER PACKS

An announcer pack is a folder of WAV files. It gives Arena Evolved's medals and game events a voice of your own. Nothing is
needed beyond the files: no game change, no list to edit.

LAYOUT
  <data folder>/announcers/<pack>/<key>.wav
  <pack> is a folder name of letters, digits, - and _ (for example my_pack). Put one folder per pack under announcers/ next to the
  game's maps folder. Every build also copies this folder, so a pack placed here is found.

FORMAT
  16-bit WAV, one or two channels. Anything else is skipped and that line keeps the game's own.

MORE THAN ONE TAKE
  <key>.wav is the line. <key>.1.wav, <key>.2.wav ... are takes that share the line evenly with it. <key>.x1.wav, <key>.x2.wav ...
  are further takes of the same line.

HOW TO PICK IT
  SETTINGS > AUDIO > ANNOUNCER lists each folder under announcers/. Pick the pack there (it is saved as "pack:<pack>" in
  game.announcer). The environment variable HALO_ANNOUNCER_PACK names a pack too and wins over the setting.

A MISSING KEY
  A pack need not have every key. A medal or event with no file keeps the map's own line, so a pack can be as small as one file.

KEYS: MEDALS (the medals that are spoken aloud; file names as shown)
  medal_double_kill.wav
  medal_triple_of_each_kill.wav
  medal_overkill.wav
  medal_killtacular.wav
  medal_killtrocity.wav
  medal_killimanjaro.wav
  medal_killtastrophe.wav
  medal_killpocalypse.wav
  medal_killionaire.wav
  medal_killing_spree.wav
  medal_killing_frenzy.wav
  medal_running_riot.wav
  medal_rampage.wav
  medal_untouchable_row_wit_untouchable.wav
  medal_invincible.wav
  medal_inconceivable.wav
  medal_unfriggenbelievable_row_wit_unfriggenbelievable.wav
  medal_sniper_rifle_w_spree.wav
  medal_sharpshooter_rifle_w_sharpshooter.wav
  medal_shotgun_shotgun_spree.wav
  medal_splatter_row_wit_spree.wav
  medal_vehicle_row_wit_manslaughter.wav
  medal_juggernaut_spree.wav
  medal_killjoy.wav
  medal_revenge.wav
  medal_first_strike.wav
  medal_perfect.wav
  medal_perfection.wav
  medal_extermination.wav
  medal_hail_to_the_king.wav
  medal_immovable_object.wav
  medal_open_season.wav
  medal_flag_captured.wav
  medal_flag_returned.wav
  medal_flag_taken.wav

KEYS: GAME EVENTS (each says the line named; the modes, flag, hill, bomb and clock events)
  play_ball.wav
  game_over.wav
  one_min_to_win.wav
  thirty_secs_to_win.wav
  flag_taken.wav
  flag_recovered.wav
  flag_returned.wav
  flag_reset.wav
  flag_captured.wav
  double_kill.wav
  triple_kill.wav
  killtacular.wav
  running_riot.wav
  killing_spree.wav
  oddball.wav
  race.wav
  slayer.wav
  capture_the_flag.wav
  hill_moved.wav
  team_king_of_the_hill.wav
  king_of_the_hill.wav
  team_oddball.wav
  team_race.wav
  team_slayer.wav
  hill_contested.wav
  hill_controlled.wav
  bomb_taken.wav
  bomb_reset.wav
  bomb_returned.wav
  bomb_detonated.wav
  extermination.wav
  territories.wav
  juggernaut.wav
  assault.wav
  round_over.wav
