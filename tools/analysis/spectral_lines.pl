# Fine spectrum 3 to 13 kHz over the first 60 ms: the strongest narrow lines (hi-hat and cymbal analysis).
# usage: perl tools/analysis/spectral_lines.pl <file.wav>...
use strict;
# fine spectrum 3-13 kHz in 15 Hz steps over the first 60 ms; print the 12 strongest local peaks per file
for my $f (@ARGV){
  open my $h,'<:raw',$f or next; local $/; my $d=<$h>; next unless substr($d,0,4) eq 'RIFF';
  my($ch,$sr); my $p=12; my $raw;
  while($p+8<=length $d){ my $id=substr($d,$p,4); my $n=unpack('V',substr($d,$p+4,4));
    if($id eq 'fmt '){ ($ch,$sr)=unpack('x2 v V',substr($d,$p+8,8)); }
    if($id eq 'data'){ $raw=substr($d,$p+8,$n); last; } $p+=8+$n+($n&1); }
  my @v=unpack('s<*',$raw); my @s; for(my $i=0;$i+$ch<=@v;$i+=$ch){ push @s,($v[$i]+$v[$i+1])/65536; }
  my $pk=0; for(@s){ $pk=abs($_) if abs($_)>$pk } my $on=0; for my $i(0..$#s){ if(abs($s[$i])>0.1*$pk){$on=$i;last} }
  my $N=int($sr*0.06); $N=@s-$on-1 if $on+$N>=@s; my @res;
  for(my $fq=3000;$fq<=13000;$fq+=15){ my $c=2*cos(2*3.14159265*$fq/$sr); my($q1,$q2)=(0,0);
    for my $i(0..$N-1){ my $w=0.5-0.5*cos(2*3.14159265*$i/$N); my $q0=$s[$on+$i]*$w+$c*$q1-$q2; $q2=$q1;$q1=$q0; }
    push @res,[$fq,sqrt(abs($q1*$q1+$q2*$q2-$c*$q1*$q2))]; }
  my @pk; for my $k(2..$#res-2){ push @pk,$res[$k] if $res[$k][1]>$res[$k-1][1] && $res[$k][1]>$res[$k-2][1] && $res[$k][1]>=$res[$k+1][1] && $res[$k][1]>$res[$k+2][1]; }
  @pk=sort{$b->[1]<=>$a->[1]}@pk; @pk=@pk[0..13] if @pk>14; my $mx=$pk[0][1];
  printf "%-14s %s\n",$f,join(' ',map{sprintf('%d(%.0f)',$_->[0],20*log($_->[1]/$mx)/log(10))}sort{$a->[0]<=>$b->[0]}@pk);
}
