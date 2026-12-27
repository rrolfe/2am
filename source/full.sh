# bash full.sh [moods...]  ->  snd/<mood>.m4a, one hour each, four at a time
mkdir -p snd; [ $# = 0 ] && set -- sleep relax chill breathe unwind cozy focus
printf '%s\n' "$@" | xargs -P${P:-4} -I{} sh -c './aud {} 3600 $(grep "^{} " gains|cut -d" " -f2) | ffmpeg -v error -y -f f32le -ar 32000 -ac 2 -i - -c:a aac -b:a 64k -movflags +faststart -metadata title="{}" snd/{}.m4a; echo done {}'
