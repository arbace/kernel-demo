# bin/lib/units_lists.bash: units_of for bin/compare (and test/units-lists-test): bin/lib/units_of.py run so that its death is never taken for an answer. It needs $repo and die.
# units_of LOG IMAGE ARCHIVE ROOT LIST [some]: LIST is made anew, what the script says goes to LOG. It must end with 0, or with `some` with 1, too, when it found each object and only functions
# without a unit are left; a Python program that dies ends with 1 as well, so its last line must be its own, of this run. An empty LIST is refused in any case.
units_of() {
  local log=$1 image=$2 archive=$3 root=$4 list=$5 some=${6:-} st=0 said
  rm -f "$list"
  said=$(python3 -I "$repo/bin/lib/units_of.py" "$image" "$archive" "$root" "$list") || st=$?
  [ -z "$said" ] || printf '%s\n' "$said" >> "$log"
  said=${said##*$'\n'}
  [[ $said == "units_of: "* ]] || die "units_of.py ended with status $st and no answer for $image"
  [ -s "$list" ] || die "units_of.py wrote no list for $image: ${said:0:300}"
  case $st:$some:$said in 0:*) ;; 1:some:*" 0 objects not found") ;; *) die "not the objects that $image was linked from: ${said:0:300}" ;; esac
}
