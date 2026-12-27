# enc.sh scene W H tag [f1]
s=$1;W=$2;H=$3;t=$4;N=${5:-1800}
C="scale=in_range=pc:out_range=tv:out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int"
TAGS="-colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv"
./vid $s $W $H 1800 0 $N | ffmpeg -v error -y -f rawvideo -pix_fmt rgb48le -s ${W}x$H -r 30 -i - -filter_complex "[0:v]split[a][b];[a]$C,format=yuv420p10le[x];[b]$C,format=yuv420p10le,noise=alls=4:allf=t,format=yuv420p[y]" \
 -map "[x]" -c:v libx265 -preset medium -crf ${CRF5:-20} -tag:v hvc1 $TAGS -x265-params log-level=none:aq-mode=3:keyint=300:psy-rd=1.2 -movflags +faststart out/$s-$t-hevc.mp4 \
 -map "[y]" -c:v libx264 -preset fast -crf ${CRF4:-23} -profile:v high $TAGS -x264-params aq-mode=3:aq-strength=1.0:keyint=300 -movflags +faststart out/$s-$t.mp4
