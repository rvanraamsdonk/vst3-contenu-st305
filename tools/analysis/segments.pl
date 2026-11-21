# Long recordings: format, segments separated by silence, onset count and common intervals per segment.
# usage: perl tools/analysis/segments.pl <file.wav>      (24-bit stereo)
use strict;
# Long recording: format, segments separated by silence, onset grid per segment.
my $f=$ARGV[0]; open my $h,'<:raw',$f or die; my $hd; read $h,$hd,12; my($ch,$sr,$bits,$fmtag,$doff,$dlen);
my $p=12; while(read $h,my $c,8){ my($id,$n)=unpack('a4 V',$c);
  if($id eq 'fmt '){ read $h,my $d,$n; ($fmtag,$ch,$sr)=unpack('v v V',$d); $bits=unpack('v',substr($d,14,2)); }
  elsif($id eq 'data'){ $doff=$p+8; $dlen=$n; last } else { seek $h,$n+($n&1),1 } $p+=8+$n+($n&1); }
my $bs=$bits/8; my $frames=$dlen/($bs*$ch);
printf "%s\n format tag=%d ch=%d sr=%d bits=%d, %.1f s\n",$f,$fmtag,$ch,$sr,$bits,$frames/$sr;
seek $h,$doff,0; my $hop=int($sr*0.002); my @env; my $buf;
while(read($h,$buf,$hop*$bs*$ch)==$hop*$bs*$ch){ my $e=0; my $k=0;
  if($bs==2){ for my $v(unpack('s<*',$buf)){ $e+=$v*$v/1073741824; $k++ } }
  elsif($bs==3){ for(my $i=0;$i<length $buf;$i+=3){ my $v=unpack('l<',substr($buf,$i,3)."\0"); $v-=16777216 if $v>=8388608; $e+=$v*$v/7.0368744e13; $k++ } }
  elsif($bs==4 && $fmtag==3){ for my $v(unpack('f<*',$buf)){ $e+=$v*$v; $k++ } }
  else { for my $v(unpack('l<*',$buf)){ $e+=$v*$v/4.6e18; $k++ } }
  push @env,sqrt($e/$k); }
my $mx=0; for(@env){ $mx=$_ if $_>$mx } printf " peak rms %.4f\n",$mx;
# segments: silence = env < mx/300 for > 0.6 s
my @seg; my $th=$mx/300; my $st=-1; my $quiet=0;
for my $i(0..$#env){ if($env[$i]>$th){ $st=$i if $st<0; $quiet=0 } else { $quiet++; if($st>=0 && $quiet>300){ push @seg,[$st,$i-$quiet]; $st=-1 } } }
push @seg,[$st,$#env] if $st>=0;
printf " %d segments\n",scalar @seg;
for my $s(@seg){ my($a,$b)=@$s;
  # onsets: env rises to > 3x the value 3 hops (6 ms) before and > mx/20, min spacing 40 ms
  my @on; my $last=-100; for my $i($a..$b){ my $prev=$i>=3?$env[$i-3]:0; if($env[$i]>$mx/25 && $env[$i]>2.5*$prev && $i-$last>20){ push @on,$i; $last=$i } }
  my @d=map{($on[$_]-$on[$_-1])*2}1..$#on; my @sd=sort{$a<=>$b}@d; my $min=$sd[int(@sd*0.1)]||0;
  # histogram of intervals
  my %hh; $hh{int($_/10)*10}++ for @d; my @top=sort{$hh{$b}<=>$hh{$a}}keys %hh; @top=@top[0..4] if @top>5;
  printf "  %7.2f-%7.2f s (%5.2f s) onsets=%3d  common intervals ms: %s\n",$a*0.002,$b*0.002,($b-$a)*0.002,scalar @on,join(' ',map{"$_(x$hh{$_})"}sort{$a<=>$b}@top);
}
