# sourced by convert.sh for every map, after the map's own fixes/<outname>.sh
# scorpion headlight lens flare: reflection bitmap_index 2 in a bitmap holding 1 bitmap (invader-build refuses it; the stock
# tag has the same value); use index 0 in the build copy and in the gate's source copy
lf="vehicles/scorpion/headlights scorpion.lens_flare"
if [ -f "tags2/$lf" ]; then
  for t in tags2 tags_src; do "$I/invader-edit" -t $t -S "reflections[0].bitmap_index" 0 "$lf" > /dev/null; done
  echo "mirrored: $lf reflections[0].bitmap_index 2 -> 0 (out of range in the source)" >> fixes.log
fi
