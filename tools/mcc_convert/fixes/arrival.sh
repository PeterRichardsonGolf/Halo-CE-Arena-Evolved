# equipment_palette[2,3,4,6] have no tag (the map is stripped of them) and no equipment instance exists (equipment[0]):
# erase the four empty entries, highest first, in the build copy and the gate source copy
scn="levels/test/arrival/arrival 2.0.scenario"
dump=$("$I/invader-edit" -t tags2 -L "$scn")
if ! printf "%s\n" "$dump" | grep -a -q "^equipment\[0\] "; then echo "arrival: equipment instances exist" >&2; exit 67; fi
for i in 6 4 3 2; do
  for t in tags2 tags_src; do "$I/invader-edit" -t $t -E "equipment_palette[$i]" "$scn" > /dev/null; done
done
echo "mirrored: equipment_palette[2,3,4,6] (empty, no instances) erased in the gate source copy too" >> fixes.log
# weapon_palette[9] has no tag either; it is the last entry and no weapon instance exists (weapons[0])
if ! printf "%s\n" "$dump" | grep -a -q "^weapons\[0\] " || ! printf "%s\n" "$dump" | grep -a -q "^weapon_palette\[10\] "; then echo "arrival: weapon palette is not as expected" >&2; exit 67; fi
for t in tags2 tags_src; do "$I/invader-edit" -t $t -E "weapon_palette[9]" "$scn" > /dev/null; done
echo "mirrored: weapon_palette[9] (empty, last, no instances) erased in the gate source copy too" >> fixes.log
