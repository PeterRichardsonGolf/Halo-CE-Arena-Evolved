# the map carries 55 MiB of marine / sergeant dialogue only through the dialogue_variants of its unarmed marine biped
# (no AI, no encounter): without it the map is 142 MiB, over the 128 MiB cap. The variants' dialogue references are cleared in the
# build copy and the gate source copy.
b="characters/marine/marine unarmed.biped"
for t in tags2 tags_src; do
  for i in 0 1 2 3 4 5; do "$I/invader-edit" -t $t -S "dialogue_variants[$i].dialogue" "" "$b" > /dev/null; done
done
echo "mirrored: $b dialogue_variants[0-5].dialogue cleared (dialogue sounds dropped to fit the 128 MiB cap)" >> fixes.log
